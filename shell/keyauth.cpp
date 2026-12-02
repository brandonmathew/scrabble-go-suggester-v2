#include "keyauth.hpp"

#include <curl/curl.h>
#include <openssl/evp.h>
#include <openssl/ssl.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <dirent.h>
#include <mutex>

#include "minijson.hpp"
#include "sglog_shim.hpp"

namespace keyauth {
namespace {

constexpr long kMaxTimestampSkewSeconds = 120;

std::string ToLower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

size_t BodyCb(void* ptr, size_t size, size_t nmemb, void* userdata) {
    size_t total = size * nmemb;
    static_cast<std::string*>(userdata)->append((const char*)ptr, total);
    return total;
}

struct HeaderBag {
    std::string signature;
    std::string timestamp;
};

size_t HeaderCb(void* ptr, size_t size, size_t nmemb, void* userdata) {
    size_t total = size * nmemb;
    std::string line((const char*)ptr, total);
    auto* bag = static_cast<HeaderBag*>(userdata);
    size_t colon = line.find(':');
    if (colon != std::string::npos) {
        std::string name = ToLower(Trim(line.substr(0, colon)));
        std::string value = Trim(line.substr(colon + 1));
        if (name == "x-signature-ed25519") bag->signature = value;
        else if (name == "x-signature-timestamp") bag->timestamp = value;
    }
    return total;
}

CURLcode SslCtxCb(CURL*, void* sslCtx, void*) {
    auto* ctx = static_cast<SSL_CTX*>(sslCtx);
#if defined(__ANDROID__)
    DIR* dir = opendir("/system/etc/security/cacerts");
    if (dir) {
        int loaded = 0;
        while (struct dirent* e = readdir(dir)) {
            if (e->d_name[0] == '.') continue;
            std::string path =
                std::string("/system/etc/security/cacerts/") + e->d_name;
            if (SSL_CTX_load_verify_locations(ctx, path.c_str(), nullptr) == 1)
                ++loaded;
        }
        closedir(dir);
        if (loaded > 0) return CURLE_OK;
    }
#endif
    SSL_CTX_set_default_verify_paths(ctx);
    return CURLE_OK;
}

void EnsureCurlInit() {
    static std::once_flag once;
    std::call_once(once, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });
}

UserInfo ParseUserInfo(const minijson::Value* info) {
    UserInfo user;
    if (!info) return user;
    user.username = info->OptString("username");
    user.ip = info->OptString("ip");
    user.hwid = info->OptString("hwid");
    user.createdAt = info->OptString("createdate");
    user.lastLogin = info->OptString("lastlogin");
    const minijson::Value* subs = info->OptArray("subscriptions");
    if (subs) {
        for (const auto& sub : subs->array) {
            if (!sub.IsObject()) continue;
            Subscription s;
            s.name = sub.OptString("subscription");
            s.key = sub.OptString("key");
            s.expires = sub.OptString("expiry");
            if (s.expires.empty()) s.expires = sub.OptString("expires");
            s.timeLeft = sub.OptString("timeleft");
            for (const auto& kv : sub.object) s.keys.push_back(kv.first);
            if (const minijson::Value* lv = sub.Find("level")) {
                if (lv->type == minijson::Value::Type::Number) {
                    s.hasLevel = true;
                    s.level = (int)lv->number;
                } else if (lv->type == minijson::Value::Type::String) {
                    std::string t = Trim(lv->str);
                    char* end = nullptr;
                    long v = std::strtol(t.c_str(), &end, 10);
                    if (!t.empty() && end && *end == '\0') {
                        s.hasLevel = true;
                        s.level = (int)v;
                    }
                }
            }
            user.subscriptions.push_back(s);
        }
    }
    return user;
}

AppInfo ParseAppInfo(const minijson::Value* info) {
    AppInfo app;
    if (!info) return app;
    app.numUsers = info->OptString("numUsers");
    app.numOnlineUsers = info->OptString("numOnlineUsers");
    app.numKeys = info->OptString("numKeys");
    app.version = info->OptString("version");
    app.customerPanelLink = info->OptString("customerPanelLink");
    app.downloadLink = info->OptString("download");
    return app;
}

bool DigestHex(const EVP_MD* md, const unsigned char* data, size_t len,
               std::string& outHex) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestLen = 0;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) return false;
    bool ok = EVP_DigestInit_ex(ctx, md, nullptr) == 1 &&
              EVP_DigestUpdate(ctx, data, len) == 1 &&
              EVP_DigestFinal_ex(ctx, digest, &digestLen) == 1;
    EVP_MD_CTX_free(ctx);
    if (ok) outHex = BytesToHex(digest, digestLen);
    return ok;
}

}


std::string Trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (unsigned char)s[b] <= 0x20) ++b;
    while (e > b && (unsigned char)s[e - 1] <= 0x20) --e;
    return s.substr(b, e - b);
}

std::string BytesToHex(const unsigned char* data, size_t len) {
    static const char* kHex = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out += kHex[(data[i] >> 4) & 0xF];
        out += kHex[data[i] & 0xF];
    }
    return out;
}

bool HexToBytes(const std::string& hex, std::vector<unsigned char>& out) {
    if (hex.size() % 2 != 0) return false;
    auto digit = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    out.clear();
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        int hi = digit(hex[i]), lo = digit(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back((unsigned char)((hi << 4) | lo));
    }
    return true;
}

std::string UrlEncodeJava(const std::string& value) {
    static const char* kHex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : value) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '*' ||
            c == '_') {
            out += (char)c;
        } else if (c == ' ') {
            out += '+';
        } else {
            out += '%';
            out += kHex[(c >> 4) & 0xF];
            out += kHex[c & 0xF];
        }
    }
    return out;
}

std::string Sha256Hex(const std::string& utf8) {
    std::string out;
    DigestHex(EVP_sha256(), (const unsigned char*)utf8.data(), utf8.size(),
              out);
    return out;
}

std::string Md5HexOfFile(const std::string& path, bool& ok) {
    ok = false;
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return "";
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) { std::fclose(f); return ""; }
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestLen = 0;
    bool good = EVP_DigestInit_ex(ctx, EVP_md5(), nullptr) == 1;
    unsigned char chunk[16384];
    size_t read;
    while (good && (read = std::fread(chunk, 1, sizeof(chunk), f)) > 0)
        good = EVP_DigestUpdate(ctx, chunk, read) == 1;
    if (good && std::ferror(f)) good = false;
    if (good) good = EVP_DigestFinal_ex(ctx, digest, &digestLen) == 1;
    EVP_MD_CTX_free(ctx);
    std::fclose(f);
    if (!good) return "";
    ok = true;
    return BytesToHex(digest, digestLen);
}

bool Client::Ed25519Verify(const unsigned char* pubKey32,
                           const unsigned char* msg, size_t msgLen,
                           const unsigned char* sig64) {
    EVP_PKEY* pkey = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr,
                                                 pubKey32, 32);
    if (!pkey) return false;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    bool ok = false;
    if (ctx) {
        ok = EVP_DigestVerifyInit(ctx, nullptr, nullptr, nullptr, pkey) == 1 &&
             EVP_DigestVerify(ctx, sig64, 64, msg, msgLen) == 1;
        EVP_MD_CTX_free(ctx);
    }
    EVP_PKEY_free(pkey);
    return ok;
}

bool Client::VerifyResponseSignature(const std::string& signatureHex,
                                     const std::string& timestamp,
                                     const std::string& body,
                                     const std::string& pubKeyHex) {
    std::string ts = Trim(timestamp);
    std::string sigHex = Trim(signatureHex);
    if (ts.size() != 10 && ts.size() != 13) return false;
    for (char c : ts)
        if (c < '0' || c > '9') return false;
    long long seconds = std::strtoll(ts.c_str(), nullptr, 10);
    if (ts.size() == 13) seconds /= 1000;
    long long now = (long long)std::time(nullptr);
    long long skew = now - seconds;
    if (skew < 0) skew = -skew;
    if (skew > kMaxTimestampSkewSeconds) return false;
    std::vector<unsigned char> sig, pub;
    if (!HexToBytes(sigHex, sig) || sig.size() != 64) return false;
    if (!HexToBytes(pubKeyHex, pub) || pub.size() != 32) return false;
    std::string message = ts + body;
    return Ed25519Verify(pub.data(), (const unsigned char*)message.data(),
                         message.size(), sig.data());
}


Client::Client() { EnsureCurlInit(); }

std::string Client::ApkMd5(const std::string& apkPath) {
    if (hashComputed_) return cachedApkHash_;
    bool ok = false;
    std::string hash = Md5HexOfFile(apkPath, ok);
    if (!ok) return "";
    cachedApkHash_ = hash;
    hashComputed_ = true;
    return cachedApkHash_;
}

Response Client::Init(const std::string& apkPath) {
    std::string hash = ApkMd5(apkPath);
    if (hash.empty())
        SGLOGW("keyauth: could not compute APK hash for init");
    std::string body = "type=init"
        "&ver=" + UrlEncodeJava(keyauth_config::Version()) +
        "&hash=" + UrlEncodeJava(hash) +
        "&name=" + UrlEncodeJava(keyauth_config::Name()) +
        "&ownerid=" + UrlEncodeJava(keyauth_config::OwnerId());
    Response response = Post(body);
    if (response.hasJson) {
        if (response.success) {
            minijson::Value json;
            if (minijson::Parse(response.rawBody, json)) {
                sessionId_ = json.OptString("sessionid", "");
                initialized_ = !sessionId_.empty();
                appInfo_ = ParseAppInfo(json.OptObject("appinfo"));
            }
            SGLOGI("keyauth: init OK, session started");
        } else {
            SGLOGW("keyauth: init failed: %s", response.message.c_str());
        }
    }
    return response;
}

Response Client::License(const std::string& key, const std::string& hwid) {
    std::string body = "type=license"
        "&key=" + UrlEncodeJava(Trim(key)) +
        "&code=" +
        "&hwid=" + UrlEncodeJava(hwid) +
        "&sessionid=" + UrlEncodeJava(sessionId_) +
        "&name=" + UrlEncodeJava(keyauth_config::Name()) +
        "&ownerid=" + UrlEncodeJava(keyauth_config::OwnerId());
    Response response = Post(body);
    if (response.hasJson) {
        if (response.success) {
            minijson::Value json;
            if (minijson::Parse(response.rawBody, json))
                userInfo_ = ParseUserInfo(json.OptObject("info"));
            SGLOGI("keyauth: license OK");
        } else {
            SGLOGW("keyauth: license failed: %s", response.message.c_str());
        }
    }
    return response;
}

Response Client::Check() {
    std::string body = "type=check"
        "&sessionid=" + UrlEncodeJava(sessionId_) +
        "&name=" + UrlEncodeJava(keyauth_config::Name()) +
        "&ownerid=" + UrlEncodeJava(keyauth_config::OwnerId());
    Response response = Post(body);
    if (response.hasJson && response.success) {
        minijson::Value json;
        if (minijson::Parse(response.rawBody, json) &&
            json.OptObject("info")) {
            userInfo_ = ParseUserInfo(json.OptObject("info"));
            SGLOGI("keyauth: check OK (user info refreshed)");
        }
    }
    return response;
}

Response Client::Post(const std::string& formBody) {
    Response response;
    EnsureCurlInit();
    CURL* curl = curl_easy_init();
    if (!curl) {
        response.networkError = true;
        response.message = "Network error: curl init failed";
        return response;
    }
    std::string body;
    HeaderBag headers;
    char errbuf[CURL_ERROR_SIZE] = {0};
    struct curl_slist* hdrs = nullptr;
    hdrs = curl_slist_append(hdrs, "Content-Type: application/x-www-form-urlencoded");

    std::string url = keyauth_config::Url();
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, formBody.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)formBody.size());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &BodyCb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, &HeaderCb);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &headers);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_SSL_CTX_FUNCTION, &SslCtxCb);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

    CURLcode rc = curl_easy_perform(curl);
    curl_slist_free_all(hdrs);
    curl_easy_cleanup(curl);
    if (rc != CURLE_OK) {
        response.success = false;
        response.networkError = true;
        response.message = std::string("Network error: ") +
                           (errbuf[0] ? errbuf : curl_easy_strerror(rc));
        SGLOGE("keyauth: request failed: %s", response.message.c_str());
        return response;
    }
    response.rawBody = body;

    if (Trim(body) == "KeyAuth_Invalid") {
        response.success = false;
        response.message = "Application not found (KeyAuth_Invalid)";
        return response;
    }

    if (!VerifyResponseSignature(headers.signature, headers.timestamp, body,
                                 keyauth_config::ResponsePubKeyHex())) {
        response.success = false;
        response.message = "Response signature verification failed";
        SGLOGE("keyauth: rejected response: bad/missing Ed25519 signature");
        return response;
    }

    minijson::Value json;
    if (!minijson::Parse(body, json) || !json.IsObject()) {
        response.success = false;
        response.networkError = true;
        response.message = "Network error: invalid JSON response";
        return response;
    }
    response.hasJson = true;
    response.success = json.OptBool("success", false);
    response.message = json.OptString("message", "");
    return response;
}

}
