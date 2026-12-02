#include "license_manager.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <thread>
#include <vector>

#include "sglog_shim.hpp"

namespace {

constexpr auto kHeartbeatInterval = std::chrono::seconds(60);
constexpr auto kRetryInterval = std::chrono::seconds(60);

std::string ReadFileTrimmed(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return "";
    std::string data;
    char buf[1024];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) data.append(buf, n);
    std::fclose(f);
    return keyauth::Trim(data);
}

bool WriteFile(const std::string& path, const std::string& data) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    std::fclose(f);
    return ok;
}

std::string NewUuid4() {
    unsigned char b[16];
    FILE* f = std::fopen("/dev/urandom", "rb");
    if (f) {
        size_t got = std::fread(b, 1, 16, f);
        std::fclose(f);
        if (got != 16) f = nullptr;
    }
    if (!f) {
        std::random_device rd;
        for (int i = 0; i < 16; ++i) b[i] = (unsigned char)(rd() & 0xFF);
    }
    b[6] = (b[6] & 0x0F) | 0x40;
    b[8] = (b[8] & 0x3F) | 0x80;
    char out[40];
    std::snprintf(out, sizeof(out),
                  "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-"
                  "%02x%02x%02x%02x%02x%02x",
                  b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9],
                  b[10], b[11], b[12], b[13], b[14], b[15]);
    return out;
}

bool ParseExpirySeconds(const std::string& expires, long long& out) {
    std::string text = keyauth::Trim(expires);
    if (text.empty()) return false;
    char* end = nullptr;
    long long value = std::strtoll(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0') return false;
    if (value > 100000000000LL) value /= 1000;
    if (value <= 0) return false;
    out = value;
    return true;
}


bool ClearJniException(JNIEnv* env, const char* what) {
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        SGLOGW("license: JNI exception cleared at %s", what);
        return true;
    }
    return false;
}

jobject GetApplication(JNIEnv* env) {
    jclass activityThread = env->FindClass("android/app/ActivityThread");
    if (!activityThread) { ClearJniException(env, "FindClass ActivityThread"); return nullptr; }
    jmethodID currentApp = env->GetStaticMethodID(
        activityThread, "currentApplication", "()Landroid/app/Application;");
    jobject app = nullptr;
    if (currentApp) {
        app = env->CallStaticObjectMethod(activityThread, currentApp);
        if (ClearJniException(env, "currentApplication")) app = nullptr;
    } else {
        ClearJniException(env, "GetStaticMethodID currentApplication");
        jmethodID currentThread = env->GetStaticMethodID(
            activityThread, "currentActivityThread",
            "()Landroid/app/ActivityThread;");
        if (currentThread) {
            jobject thread = env->CallStaticObjectMethod(activityThread, currentThread);
            ClearJniException(env, "currentActivityThread");
            if (thread) {
                jmethodID getApp = env->GetMethodID(
                    activityThread, "getApplication", "()Landroid/app/Application;");
                if (getApp) {
                    app = env->CallObjectMethod(thread, getApp);
                    if (ClearJniException(env, "getApplication")) app = nullptr;
                } else {
                    ClearJniException(env, "GetMethodID getApplication");
                }
            }
        } else {
            ClearJniException(env, "GetStaticMethodID currentActivityThread");
        }
    }
    return app;
}

std::string JStringToUtf8(JNIEnv* env, jstring s) {
    if (!s) return "";
    const char* chars = env->GetStringUTFChars(s, nullptr);
    if (!chars) { ClearJniException(env, "GetStringUTFChars"); return ""; }
    std::string out(chars);
    env->ReleaseStringUTFChars(s, chars);
    return out;
}

std::string GetAndroidId(JNIEnv* env, jobject context) {
    jclass ctxClass = env->GetObjectClass(context);
    if (!ctxClass) return "";
    jmethodID getResolver = env->GetMethodID(
        ctxClass, "getContentResolver", "()Landroid/content/ContentResolver;");
    if (!getResolver) { ClearJniException(env, "getContentResolver id"); return ""; }
    jobject resolver = env->CallObjectMethod(context, getResolver);
    if (ClearJniException(env, "getContentResolver") || !resolver) return "";
    jclass secure = env->FindClass("android/provider/Settings$Secure");
    if (!secure) { ClearJniException(env, "FindClass Settings$Secure"); return ""; }
    jmethodID getString = env->GetStaticMethodID(
        secure, "getString",
        "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
    if (!getString) { ClearJniException(env, "getString id"); return ""; }
    jstring name = env->NewStringUTF("android_id");
    auto* value = (jstring)env->CallStaticObjectMethod(secure, getString, resolver, name);
    if (ClearJniException(env, "Settings.Secure.getString")) return "";
    return JStringToUtf8(env, value);
}

std::string GetPackageCodePath(JNIEnv* env, jobject context) {
    jclass ctxClass = env->GetObjectClass(context);
    if (!ctxClass) return "";
    jmethodID mid = env->GetMethodID(ctxClass, "getPackageCodePath",
                                     "()Ljava/lang/String;");
    if (!mid) { ClearJniException(env, "getPackageCodePath id"); return ""; }
    auto* value = (jstring)env->CallObjectMethod(context, mid);
    if (ClearJniException(env, "getPackageCodePath")) return "";
    return JStringToUtf8(env, value);
}

}

LicenseManager& LicenseManager::Get() {
    static LicenseManager instance;
    return instance;
}

void LicenseManager::Init(JavaVM* vm, const std::string& filesDir) {
    if (initDone_) return;
    initDone_ = true;
    vm_ = vm;
    filesDir_ = filesDir;

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        std::string sub = ReadFileTrimmed(filesDir_ + "/sgsuggest.subinfo");
        std::vector<std::string> lines;
        for (size_t pos = 0;;) {
            size_t nl = sub.find('\n', pos);
            if (nl == std::string::npos) {
                lines.push_back(keyauth::Trim(sub.substr(pos)));
                break;
            }
            lines.push_back(keyauth::Trim(sub.substr(pos, nl - pos)));
            pos = nl + 1;
        }
        if (!lines.empty()) subName_ = lines[0];
        if (lines.size() > 1) expiryText_ = lines[1];
        for (size_t i = 2; i < lines.size(); ++i) {
            const std::string& ln = lines[i];
            int tv = -1;
            if (std::sscanf(ln.c_str(), "tier=%d", &tv) == 1)
                persistedTier_ = tv;
            else if (ln.rfind("expires=", 0) == 0)
                expiryDateText_ = ln.substr(8);
            else if (ln.rfind("timeleft=", 0) == 0)
                timeLeftText_ = ln.substr(9);
        }
        savedKey_ = ReadFileTrimmed(filesDir_ + "/sgsuggest.license");
        if (!subName_.empty())
            SGLOGI("license: persisted subinfo: sub='%s' tier=%d "
                   "(display only until validated)",
                   subName_.c_str(), persistedTier_);
    }

    std::thread(&LicenseManager::NetThreadMain, this).detach();

    if (!savedKey_.empty()) {
        SGLOGI("license: saved key found (len %zu), auto-validating",
               savedKey_.size());
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            state_ = LicState::Checking;
        }
        ActivateAsync(savedKey_);
    } else {
        SGLOGI("license: no saved key; activation panel will show");
    }
}

LicState LicenseManager::State() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_;
}

std::string LicenseManager::PanelStatusText() const {
    if (checkInFlight_.load()) return "Checking\xE2\x80\xA6";
    std::lock_guard<std::mutex> lock(stateMutex_);
    switch (state_) {
        case LicState::Licensed: return "";
        case LicState::Checking: return "Checking\xE2\x80\xA6";
        case LicState::Invalid:
            return lastMessage_.empty() ? "Invalid key" : lastMessage_;
        case LicState::NetworkError:
            return "Network error \xE2\x80\x94 will retry";
        case LicState::Unlicensed:
        default:
            return lastMessage_.empty() ? "Enter your license key"
                                        : lastMessage_;
    }
}

std::string LicenseManager::LastMessage() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return lastMessage_;
}

std::string LicenseManager::SubscriptionName() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return subName_;
}

std::string LicenseManager::ExpiryText() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return expiryText_;
}

std::string LicenseManager::ExpiryDateText() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return expiryDateText_;
}

std::string LicenseManager::TimeLeftText() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return timeLeftText_;
}

std::string LicenseManager::SavedKey() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return savedKey_;
}

void LicenseManager::ActivateAsync(const std::string& key) {
    {
        std::lock_guard<std::mutex> lock(jobMutex_);
        jobs_.clear();
        jobs_.push_back(Job{key});
    }
    jobCv_.notify_all();
}

void LicenseManager::SetLicensed(bool licensed) {
    bool was = licensed_.exchange(licensed);
    if (was != licensed)
        SGLOGI("license: gate %s", licensed ? "OPEN (licensed)" : "CLOSED");
}

void LicenseManager::SaveKey(const std::string& key) {
    if (WriteFile(filesDir_ + "/sgsuggest.license", key)) {
        std::lock_guard<std::mutex> lock(stateMutex_);
        savedKey_ = key;
    } else {
        SGLOGE("license: could not persist key file");
    }
}

void LicenseManager::SaveSubInfo() {
    std::string name, expiry, expiryDate, timeLeft;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        name = subName_;
        expiry = expiryText_;
        expiryDate = expiryDateText_;
        timeLeft = timeLeftText_;
    }
    WriteFile(filesDir_ + "/sgsuggest.subinfo",
              name + "\n" + expiry + "\ntier=" +
                  std::to_string(tier_.load()) + "\nexpires=" + expiryDate +
                  "\ntimeleft=" + timeLeft + "\n");
}

int LicenseManager::TierForSubscriptionName(const std::string& name) {
    std::string n = keyauth::Trim(name);
    for (char& c : n) c = (char)std::tolower((unsigned char)c);
    if (n == "free") return 0;
    if (n == "basic") return 1;
    if (n == "premium") return 2;
    return -1;
}

int LicenseManager::RememberSubscription(bool logDetail) {
    const auto& subs = client_.GetUserInfo().subscriptions;
    if (subs.empty()) {
        tier_.store(-1);
        if (logDetail)
            SGLOGI("license: no subscriptions in response; tier invalid");
        return -1;
    }
    const keyauth::Subscription& sub = subs[0];
    std::string expiry = FormatExpiry(sub.expires);
    if (expiry.empty()) expiry = sub.timeLeft;
    std::string expiryDate = FormatExpiryDate(sub.expires);
    std::string timeLeft = expiryDate == "Lifetime"
                               ? "Lifetime"
                               : FormatTimeLeft(sub.timeLeft);
    int tier = TierForSubscriptionName(sub.name);
    bool changed;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        changed = subName_ != sub.name || expiryText_ != expiry ||
                  expiryDateText_ != expiryDate ||
                  timeLeftText_ != timeLeft || tier_.load() != tier;
        subName_ = sub.name;
        expiryText_ = expiry;
        expiryDateText_ = expiryDate;
        timeLeftText_ = timeLeft;
    }
    tier_.store(tier);
    if (changed) SaveSubInfo();
    if (logDetail) {
        std::string keys;
        for (size_t i = 0; i < sub.keys.size(); ++i) {
            if (i) keys += ", ";
            keys += sub.keys[i];
        }
        char levelBuf[32];
        if (sub.hasLevel)
            std::snprintf(levelBuf, sizeof(levelBuf), "%d", sub.level);
        else
            std::snprintf(levelBuf, sizeof(levelBuf), "absent");
        SGLOGI("license: subscription[0] keys: [%s] name='%s' level=%s "
               "(%zu subscription(s) in response)",
               keys.c_str(), sub.name.c_str(), levelBuf, subs.size());
        if (tier >= 0)
            SGLOGI("license: tier=%d via subscription name '%s'", tier,
                   sub.name.c_str());
        else
            SGLOGI("license: tier invalid (sub='%s')", sub.name.c_str());
        SGLOGI("license: subscription '%s', %s", sub.name.c_str(),
               expiry.c_str());
    }
    return tier;
}

std::string LicenseManager::TierBlockedMessage() const {
    const auto& subs = client_.GetUserInfo().subscriptions;
    if (subs.empty())
        return "This license has no subscription - not an access tier";
    const keyauth::Subscription& sub = subs[0];
    std::string msg = "Subscription '" + sub.name + "'";
    if (sub.hasLevel)
        msg += " (level " + std::to_string(sub.level) + ")";
    msg += " is not an access tier";
    return msg;
}

std::string LicenseManager::FormatExpiry(const std::string& expires) {
    long long value;
    if (!ParseExpirySeconds(expires, value)) return "";
    std::time_t t = (std::time_t)value;
    std::tm tmv {};
#if defined(_WIN32)
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    if (tmv.tm_year + 1900 >= 2100) return "Lifetime";
    static const char* kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Expires %s %d, %d",
                  kMonths[tmv.tm_mon], tmv.tm_mday, tmv.tm_year + 1900);
    return buf;
}

std::string LicenseManager::FormatExpiryDate(const std::string& expires) {
    long long value;
    if (!ParseExpirySeconds(expires, value)) return "";
    std::time_t t = (std::time_t)value;
    std::tm tmv {};
#if defined(_WIN32)
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    if (tmv.tm_year + 1900 >= 2100) return "Lifetime";
    static const char* kMonths[] = {
        "January", "February", "March",     "April",   "May",      "June",
        "July",    "August",   "September", "October", "November", "December"};
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s %d, %d", kMonths[tmv.tm_mon],
                  tmv.tm_mday, tmv.tm_year + 1900);
    return buf;
}

std::string LicenseManager::FormatTimeLeft(const std::string& timeLeft) {
    std::string text = keyauth::Trim(timeLeft);
    if (text.empty()) return "";
    char* end = nullptr;
    long long secs = std::strtoll(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || secs <= 0) return "";
    auto plural = [](long long n, const char* unit) {
        return std::to_string(n) + " " + unit + (n == 1 ? "" : "s");
    };
    long long days = secs / 86400;
    if (days >= 365) {
        long long years = days / 365;
        long long months = (days % 365) / 30;
        std::string out = plural(years, "year");
        if (months > 0) out += ", " + plural(months, "month");
        return out;
    }
    if (days >= 30) {
        long long months = days / 30;
        long long remDays = days % 30;
        std::string out = plural(months, "month");
        if (remDays > 0) out += ", " + plural(remDays, "day");
        return out;
    }
    if (days >= 1) return plural(days, "day");
    long long hours = secs / 3600;
    if (hours >= 1) return plural(hours, "hour");
    long long minutes = secs / 60;
    if (minutes < 1) minutes = 1;
    return plural(minutes, "minute");
}

std::string LicenseManager::ComputeHwid(void* envVoid) {
    if (!hwidCache_.empty()) return hwidCache_;
    auto* env = static_cast<JNIEnv*>(envVoid);
    std::string androidId;
    if (env && appContext_) androidId = GetAndroidId(env, (jobject)appContext_);
    if (androidId.empty()) {
        std::string path = filesDir_ + "/sgsuggest.installid";
        androidId = ReadFileTrimmed(path);
        if (androidId.empty()) {
            androidId = "install-" + NewUuid4();
            WriteFile(path, androidId);
            SGLOGI("license: ANDROID_ID unavailable; created install id");
        }
    }
    std::string hash = keyauth::Sha256Hex(androidId);
    hwidCache_ = hash.empty() ? androidId : hash;
    return hwidCache_;
}

void LicenseManager::RequestClipboardText() {
    {
        std::lock_guard<std::mutex> lock(clipMutex_);
        clipRequested_ = true;
        clipReady_ = false;
        clipText_.clear();
    }
    jobCv_.notify_all();
}

bool LicenseManager::PollClipboardText(std::string& out) {
    std::lock_guard<std::mutex> lock(clipMutex_);
    if (!clipReady_) return false;
    out = clipText_;
    clipText_.clear();
    clipReady_ = false;
    return true;
}

std::string LicenseManager::ReadClipboardViaJni() {
    auto* env = static_cast<JNIEnv*>(jniEnv_);
    if (!env || !appContext_) return "";
    jobject ctx = (jobject)appContext_;
    std::string result;
    jobject cm = nullptr, clip = nullptr, item = nullptr;
    jstring text = nullptr;

    jclass ctxCls = env->GetObjectClass(ctx);
    jmethodID getSvc = nullptr;
    if (ctxCls) {
        getSvc = env->GetMethodID(ctxCls, "getSystemService",
                                  "(Ljava/lang/String;)Ljava/lang/Object;");
        env->DeleteLocalRef(ctxCls);
    }
    if (!getSvc) { ClearJniException(env, "clipboard getSystemService id"); return ""; }
    jstring svcName = env->NewStringUTF("clipboard");
    if (svcName) {
        cm = env->CallObjectMethod(ctx, getSvc, svcName);
        if (ClearJniException(env, "clipboard getSystemService")) cm = nullptr;
        env->DeleteLocalRef(svcName);
    }
    if (cm) {
        jclass cmCls = env->GetObjectClass(cm);
        jmethodID getClip = nullptr;
        if (cmCls) {
            getClip = env->GetMethodID(cmCls, "getPrimaryClip",
                                       "()Landroid/content/ClipData;");
            env->DeleteLocalRef(cmCls);
        }
        if (getClip) {
            clip = env->CallObjectMethod(cm, getClip);
            if (ClearJniException(env, "getPrimaryClip")) clip = nullptr;
        } else {
            ClearJniException(env, "getPrimaryClip id");
        }
    }
    if (clip) {
        jclass clipCls = env->GetObjectClass(clip);
        jmethodID getCount = nullptr, getItem = nullptr;
        if (clipCls) {
            getCount = env->GetMethodID(clipCls, "getItemCount", "()I");
            getItem = env->GetMethodID(
                clipCls, "getItemAt",
                "(I)Landroid/content/ClipData$Item;");
            env->DeleteLocalRef(clipCls);
        }
        int count = 0;
        if (getCount) {
            count = env->CallIntMethod(clip, getCount);
            if (ClearJniException(env, "getItemCount")) count = 0;
        } else {
            ClearJniException(env, "getItemCount id");
        }
        if (getItem && count > 0) {
            item = env->CallObjectMethod(clip, getItem, 0);
            if (ClearJniException(env, "getItemAt")) item = nullptr;
        }
    }
    if (item) {
        jclass itemCls = env->GetObjectClass(item);
        jmethodID coerce = nullptr;
        if (itemCls) {
            coerce = env->GetMethodID(
                itemCls, "coerceToText",
                "(Landroid/content/Context;)Ljava/lang/CharSequence;");
            env->DeleteLocalRef(itemCls);
        }
        jobject cs = nullptr;
        if (coerce) {
            cs = env->CallObjectMethod(item, coerce, ctx);
            if (ClearJniException(env, "coerceToText")) cs = nullptr;
        } else {
            ClearJniException(env, "coerceToText id");
        }
        if (cs) {
            jclass csCls = env->GetObjectClass(cs);
            jmethodID toStr = nullptr;
            if (csCls) {
                toStr = env->GetMethodID(csCls, "toString",
                                         "()Ljava/lang/String;");
                env->DeleteLocalRef(csCls);
            }
            if (toStr) {
                text = (jstring)env->CallObjectMethod(cs, toStr);
                if (ClearJniException(env, "CharSequence.toString"))
                    text = nullptr;
            } else {
                ClearJniException(env, "toString id");
            }
            env->DeleteLocalRef(cs);
        }
    }
    if (text) {
        result = JStringToUtf8(env, text);
        env->DeleteLocalRef(text);
    }
    if (item) env->DeleteLocalRef(item);
    if (clip) env->DeleteLocalRef(clip);
    if (cm) env->DeleteLocalRef(cm);
    return result;
}

void LicenseManager::NetThreadMain() {
    JNIEnv* env = nullptr;
    if (vm_) {
        if (vm_->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
            if (vm_->AttachCurrentThread(&env, nullptr) != JNI_OK) env = nullptr;
        }
    }
    jniEnv_ = env;
    if (env) {
        jobject app = GetApplication(env);
        if (app) appContext_ = env->NewGlobalRef(app);
        else SGLOGW("license: could not obtain application context via JNI");
    } else {
        SGLOGW("license: network thread could not attach to the JVM");
    }

    for (;;) {
        Job job;
        bool haveJob = false;
        {
            std::unique_lock<std::mutex> lock(jobMutex_);
            if (jobs_.empty())
                jobCv_.wait_for(lock, std::chrono::milliseconds(250));
            if (!jobs_.empty()) {
                job = jobs_.front();
                jobs_.pop_front();
                haveJob = true;
            }
        }
        if (haveJob) DoVerify(job.key);

        bool clipDue = false;
        {
            std::lock_guard<std::mutex> lock(clipMutex_);
            clipDue = clipRequested_;
            if (clipDue) clipRequested_ = false;
        }
        if (clipDue) {
            std::string text = ReadClipboardViaJni();
            {
                std::lock_guard<std::mutex> lock(clipMutex_);
                clipText_ = text;
                clipReady_ = true;
            }
            SGLOGI("license: clipboard read done (len %zu)", text.size());
        }

        auto now = std::chrono::steady_clock::now();
        bool heartbeatDue = false;
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            heartbeatDue = heartbeatActive_ && licensed_.load() &&
                           now >= nextHeartbeat_;
        }
        if (heartbeatDue) DoHeartbeatCheck();

        bool retryDue = false;
        std::string retryKey;
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            if (state_ == LicState::NetworkError && !licensed_.load() &&
                !pendingRetryKey_.empty() && now >= nextRetry_ &&
                !checkInFlight_.load()) {
                retryDue = true;
                retryKey = pendingRetryKey_;
            }
        }
        if (retryDue) {
            SGLOGI("license: retrying validation after network error");
            DoVerify(retryKey);
        }
    }
}

void LicenseManager::DoVerify(const std::string& key) {
    checkInFlight_.store(true);
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (!licensed_.load()) state_ = LicState::Checking;
    }
    auto finish = [this](LicState st, const std::string& message) {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = st;
        lastMessage_ = message;
        checkInFlight_.store(false);
    };

    std::string keyToUse = keyauth::Trim(key);
    if (keyToUse.empty()) {
        SetLicensed(false);
        finish(LicState::Unlicensed, "Enter a license key first");
        return;
    }

    if (!client_.IsInitialized()) {
        std::string apkPath;
        if (jniEnv_ && appContext_)
            apkPath = GetPackageCodePath((JNIEnv*)jniEnv_, (jobject)appContext_);
        keyauth::Response init = client_.Init(apkPath);
        if (!init.success) {
            SetLicensed(false);
            if (init.networkError) {
                {
                    std::lock_guard<std::mutex> lock(stateMutex_);
                    pendingRetryKey_ = keyToUse;
                    nextRetry_ = std::chrono::steady_clock::now() + kRetryInterval;
                }
                finish(LicState::NetworkError, init.message);
            } else {
                finish(LicState::Invalid, init.message);
            }
            return;
        }
    }

    std::string hwid = ComputeHwid(jniEnv_);
    keyauth::Response lic = client_.License(keyToUse, hwid);
    if (lic.success) {
        int tier = RememberSubscription(true);
        SaveKey(keyToUse);
        if (tier < 0) {
            std::string msg = TierBlockedMessage();
            SetLicensed(false);
            finish(LicState::Invalid, msg);
            SGLOGW("license: key valid but %s - no access", msg.c_str());
            return;
        }
        SetLicensed(true);
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            pendingRetryKey_.clear();
            heartbeatActive_ = true;
            nextHeartbeat_ = std::chrono::steady_clock::now() + kHeartbeatInterval;
        }
        finish(LicState::Licensed,
               lic.message.empty() ? "License Activated (VIP)" : lic.message);
        SGLOGI("license: activation succeeded");
    } else {
        SetLicensed(false);
        if (lic.networkError) {
            {
                std::lock_guard<std::mutex> lock(stateMutex_);
                pendingRetryKey_ = keyToUse;
                nextRetry_ = std::chrono::steady_clock::now() + kRetryInterval;
            }
            finish(LicState::NetworkError, lic.message);
        } else {
            finish(LicState::Invalid,
                   lic.message.empty() ? "License check failed" : lic.message);
        }
    }
}

void LicenseManager::DoHeartbeatCheck() {
    keyauth::Response resp = client_.Check();
    auto now = std::chrono::steady_clock::now();
    if (resp.success) {
        int oldTier = tier_.load();
        int newTier = RememberSubscription(false);
        if (newTier < 0) {
            std::string msg = TierBlockedMessage();
            SGLOGW("license: heartbeat tier invalidated (was %d): %s - "
                   "locking", oldTier, msg.c_str());
            {
                std::lock_guard<std::mutex> lock(stateMutex_);
                heartbeatActive_ = false;
            }
            SetLicensed(false);
            std::lock_guard<std::mutex> lock(stateMutex_);
            state_ = LicState::Invalid;
            lastMessage_ = msg;
            return;
        }
        if (newTier != oldTier)
            SGLOGI("license: tier changed %d -> %d (heartbeat)", oldTier,
                   newTier);
        std::lock_guard<std::mutex> lock(stateMutex_);
        nextHeartbeat_ = now + kHeartbeatInterval;
    } else if (resp.networkError) {
        SGLOGW("license: heartbeat network error (staying licensed): %s",
               resp.message.c_str());
        std::lock_guard<std::mutex> lock(stateMutex_);
        nextHeartbeat_ = now + kHeartbeatInterval;
    } else {
        SGLOGW("license: heartbeat rejected by server, locking: %s",
               resp.message.c_str());
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            heartbeatActive_ = false;
        }
        SetLicensed(false);
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = LicState::Invalid;
        lastMessage_ = resp.message;
    }
}
