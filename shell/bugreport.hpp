#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

namespace bugreport {

constexpr int64_t kCooldownSeconds = 120;

inline const uint32_t* CrcTable() {
    static uint32_t table[256];
    static bool built = [] {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        return true;
    }();
    (void)built;
    return table;
}

inline uint32_t Crc32(const uint8_t* data, size_t len) {
    const uint32_t* table = CrcTable();
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i)
        crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

inline std::string JsonEscape(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (unsigned char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += (char)c;
                }
        }
    }
    return out;
}

inline std::string Utf8SafeTruncate(const std::string& in, size_t maxBytes) {
    if (in.size() <= maxBytes) return in;
    size_t cut = maxBytes;
    size_t lead = cut;
    while (lead > 0 && (in[lead - 1] & 0xC0) == 0x80) --lead;
    if (lead > 0) {
        unsigned char b = (unsigned char)in[lead - 1];
        size_t need = 0;
        if ((b & 0x80) == 0x00) need = 1;
        else if ((b & 0xE0) == 0xC0) need = 2;
        else if ((b & 0xF0) == 0xE0) need = 3;
        else if ((b & 0xF8) == 0xF0) need = 4;
        if (need > 1 && cut - (lead - 1) < need) cut = lead - 1;
    }
    return in.substr(0, cut);
}

inline std::string Iso8601Utc(int64_t epoch) {
    std::time_t t = (std::time_t)epoch;
    struct tm tmv {};
#if defined(_WIN32)
    gmtime_s(&tmv, &t);
#else
    gmtime_r(&t, &tmv);
#endif
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ",
                  tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                  tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    return buf;
}

inline bool CooldownActive(int64_t lastEpoch, int64_t nowEpoch,
                           int64_t& remainingOut) {
    remainingOut = 0;
    if (lastEpoch <= 0) return false;
    int64_t elapsed = nowEpoch - lastEpoch;
    if (elapsed < 0) {
        remainingOut = kCooldownSeconds;
        return true;
    }
    if (elapsed >= kCooldownSeconds) return false;
    remainingOut = kCooldownSeconds - elapsed;
    return true;
}

struct ZipEntry {
    std::string name;
    std::vector<uint8_t> data;
};

inline void ZipPut16(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back((uint8_t)(v & 0xFF));
    out.push_back((uint8_t)((v >> 8) & 0xFF));
}
inline void ZipPut32(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back((uint8_t)(v & 0xFF));
    out.push_back((uint8_t)((v >> 8) & 0xFF));
    out.push_back((uint8_t)((v >> 16) & 0xFF));
    out.push_back((uint8_t)((v >> 24) & 0xFF));
}

inline bool BuildZip(const std::vector<ZipEntry>& entries,
                     std::vector<uint8_t>& out) {
    out.clear();
    if (entries.empty() || entries.size() > 0xFFFF) return false;
    const uint32_t kDosTime = 0;
    const uint32_t kDosDate = (uint32_t)((46u << 9) | (1u << 5) | 1u);
    std::vector<uint32_t> offsets;
    std::vector<uint32_t> crcs;
    for (const auto& e : entries) {
        if (e.name.empty() || e.name.size() > 0xFFFF) return false;
        if (e.data.size() > 0xFFFFFFFFull) return false;
        offsets.push_back((uint32_t)out.size());
        uint32_t crc = Crc32(e.data.data(), e.data.size());
        crcs.push_back(crc);
        ZipPut32(out, 0x04034b50u);
        ZipPut16(out, 20);
        ZipPut16(out, 0x0800);
        ZipPut16(out, 0);
        ZipPut16(out, kDosTime);
        ZipPut16(out, kDosDate);
        ZipPut32(out, crc);
        ZipPut32(out, (uint32_t)e.data.size());
        ZipPut32(out, (uint32_t)e.data.size());
        ZipPut16(out, (uint32_t)e.name.size());
        ZipPut16(out, 0);
        out.insert(out.end(), e.name.begin(), e.name.end());
        out.insert(out.end(), e.data.begin(), e.data.end());
    }
    uint32_t cdStart = (uint32_t)out.size();
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        ZipPut32(out, 0x02014b50u);
        ZipPut16(out, 20);
        ZipPut16(out, 20);
        ZipPut16(out, 0x0800);
        ZipPut16(out, 0);
        ZipPut16(out, kDosTime);
        ZipPut16(out, kDosDate);
        ZipPut32(out, crcs[i]);
        ZipPut32(out, (uint32_t)e.data.size());
        ZipPut32(out, (uint32_t)e.data.size());
        ZipPut16(out, (uint32_t)e.name.size());
        ZipPut16(out, 0);
        ZipPut16(out, 0);
        ZipPut16(out, 0);
        ZipPut16(out, 0);
        ZipPut32(out, 0);
        ZipPut32(out, offsets[i]);
        out.insert(out.end(), e.name.begin(), e.name.end());
    }
    uint32_t cdSize = (uint32_t)out.size() - cdStart;
    ZipPut32(out, 0x06054b50u);
    ZipPut16(out, 0);
    ZipPut16(out, 0);
    ZipPut16(out, (uint32_t)entries.size());
    ZipPut16(out, (uint32_t)entries.size());
    ZipPut32(out, cdSize);
    ZipPut32(out, cdStart);
    ZipPut16(out, 0);
    return true;
}

inline std::string BuildEmbedJson(const std::string& category,
                                  const std::string& details,
                                  const std::string& version,
                                  const std::string& plan,
                                  const std::string& gameMode,
                                  const std::string& timestampIso) {
    auto field = [](const char* name, const std::string& value, bool inl) {
        std::string v = value.empty() ? "n/a" : value;
        return std::string("{\"name\":\"") + name + "\",\"value\":\"" +
               JsonEscape(v) + "\",\"inline\":" + (inl ? "true" : "false") +
               "}";
    };
    std::string desc = details.empty() ? "No details provided." : details;
    std::string out = "{\"username\":\"ScrabbleGo Suggester\",\"embeds\":[{";
    out += "\"title\":\"Bug Report\",\"description\":\"" +
           JsonEscape(desc) + "\",\"fields\":[";
    out += field("Category", category, true);
    out += ",";
    out += field("Version", version, true);
    out += ",";
    out += field("Plan", plan, true);
    out += ",";
    out += field("Game mode", gameMode, false);
    out += ",";
    out += field("Timestamp", timestampIso, true);
    out += "]}]}";
    return out;
}

}
