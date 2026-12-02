#pragma once

#include <string>
#include <vector>

#include "sgobf.h"

namespace keyauth_config {
inline std::string Name() {
    auto v = SG_OBF("ScrabbleGo");
    return std::string(v.c_str(), v.size());
}
inline std::string OwnerId() {
    auto v = SG_OBF("0OgXSJNEd1");
    return std::string(v.c_str(), v.size());
}
inline std::string Version() {
    auto v = SG_OBF("1.0");
    return std::string(v.c_str(), v.size());
}
inline std::string Url() {
    auto v = SG_OBF("https://keyauth.win/api/1.3/");
    return std::string(v.c_str(), v.size());
}
inline std::string ResponsePubKeyHex() {
    auto v = SG_OBF(
        "5586b4bc69c7a4b487e4563a4cd96afd39140f919bd31cea7d1c6a1e8439422b");
    return std::string(v.c_str(), v.size());
}
inline constexpr const char* KA_PATH = "";
}

namespace keyauth {

struct Subscription {
    std::string name;
    std::string key;
    std::string expires;
    std::string timeLeft;
    std::vector<std::string> keys;
    bool hasLevel = false;
    int level = -1;
};

struct UserInfo {
    std::string username;
    std::string ip;
    std::string hwid;
    std::string createdAt;
    std::string lastLogin;
    std::vector<Subscription> subscriptions;
};

struct AppInfo {
    std::string numUsers;
    std::string numOnlineUsers;
    std::string numKeys;
    std::string version;
    std::string customerPanelLink;
    std::string downloadLink;
};

struct Response {
    bool success = false;
    bool networkError = false;
    std::string message;
    std::string rawBody;
    bool hasJson = false;
};

class Client {
public:
    Client();

    Response Init(const std::string& apkPath);
    Response License(const std::string& key, const std::string& hwid);
    Response Check();

    bool IsInitialized() const { return initialized_; }
    const std::string& SessionId() const { return sessionId_; }
    const UserInfo& GetUserInfo() const { return userInfo_; }
    const AppInfo& GetAppInfo() const { return appInfo_; }

    static bool VerifyResponseSignature(const std::string& signatureHex,
                                        const std::string& timestamp,
                                        const std::string& body,
                                        const std::string& pubKeyHex);
    static bool Ed25519Verify(const unsigned char* pubKey32,
                              const unsigned char* msg, size_t msgLen,
                              const unsigned char* sig64);

private:
    Response Post(const std::string& formBody);
    std::string ApkMd5(const std::string& apkPath);

    std::string sessionId_;
    bool initialized_ = false;
    UserInfo userInfo_;
    AppInfo appInfo_;
    std::string cachedApkHash_;
    bool hashComputed_ = false;
};

std::string UrlEncodeJava(const std::string& value);
std::string BytesToHex(const unsigned char* data, size_t len);
bool HexToBytes(const std::string& hex, std::vector<unsigned char>& out);
std::string Trim(const std::string& s);
std::string Sha256Hex(const std::string& utf8);
std::string Md5HexOfFile(const std::string& path, bool& ok);

}
