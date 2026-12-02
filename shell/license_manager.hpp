#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>

#include <jni.h>

#include "keyauth.hpp"

enum class LicState { Unlicensed, Checking, Licensed, Invalid, NetworkError };

class LicenseManager {
public:
    static LicenseManager& Get();

    void Init(JavaVM* vm, const std::string& filesDir);

    bool IsLicensed() const {
        return licensed_.load() && tier_.load() >= 0;
    }
    LicState State() const;
    bool CheckInFlight() const { return checkInFlight_.load(); }

    int Tier() const { return tier_.load(); }
    static int TierForSubscriptionName(const std::string& name);

    void RequestClipboardText();
    bool PollClipboardText(std::string& out);

    std::string PanelStatusText() const;
    std::string LastMessage() const;
    std::string SubscriptionName() const;
    std::string ExpiryText() const;
    std::string ExpiryDateText() const;
    std::string TimeLeftText() const;
    std::string SavedKey() const;

    void ActivateAsync(const std::string& key);

    static std::string FormatExpiry(const std::string& expires);
    static std::string FormatExpiryDate(const std::string& expires);
    static std::string FormatTimeLeft(const std::string& timeLeft);

private:
    LicenseManager() = default;
    LicenseManager(const LicenseManager&) = delete;
    LicenseManager& operator=(const LicenseManager&) = delete;

    void NetThreadMain();
    void DoVerify(const std::string& key);
    void DoHeartbeatCheck();
    void SetLicensed(bool licensed);
    int RememberSubscription(bool logDetail);
    std::string TierBlockedMessage() const;
    void SaveKey(const std::string& key);
    void SaveSubInfo();
    std::string ComputeHwid(void* env);
    std::string ReadClipboardViaJni();

    JavaVM* vm_ = nullptr;
    std::string filesDir_;
    bool initDone_ = false;

    std::atomic<bool> licensed_{false};
    std::atomic<bool> checkInFlight_{false};
    std::atomic<int> tier_{-1};

    mutable std::mutex stateMutex_;
    LicState state_ = LicState::Unlicensed;
    std::string lastMessage_;
    std::string subName_;
    std::string expiryText_;
    std::string expiryDateText_;
    std::string timeLeftText_;
    int persistedTier_ = -1;
    std::string savedKey_;
    std::string pendingRetryKey_;
    std::chrono::steady_clock::time_point nextRetry_{};
    bool heartbeatActive_ = false;
    std::chrono::steady_clock::time_point nextHeartbeat_{};

    struct Job { std::string key; };
    std::mutex jobMutex_;
    std::condition_variable jobCv_;
    std::deque<Job> jobs_;

    std::mutex clipMutex_;
    bool clipRequested_ = false;
    bool clipReady_ = false;
    std::string clipText_;

    keyauth::Client client_;
    void* jniEnv_ = nullptr;
    void* appContext_ = nullptr;
    std::string hwidCache_;
};
