#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace minijson {

struct Value {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string str;
    std::vector<Value> array;
    std::vector<std::pair<std::string, Value>> object;

    bool IsObject() const { return type == Type::Object; }
    bool IsArray() const { return type == Type::Array; }

    const Value* Find(const std::string& key) const {
        if (type != Type::Object) return nullptr;
        for (auto& kv : object)
            if (kv.first == key) return &kv.second;
        return nullptr;
    }
    std::string OptString(const std::string& key,
                          const std::string& def = "") const {
        const Value* v = Find(key);
        if (!v) return def;
        switch (v->type) {
            case Type::String: return v->str;
            case Type::Bool: return v->boolean ? "true" : "false";
            case Type::Number: {
                if (v->number == (double)(long long)v->number) {
                    return std::to_string((long long)v->number);
                }
                return std::to_string(v->number);
            }
            default: return def;
        }
    }
    bool OptBool(const std::string& key, bool def = false) const {
        const Value* v = Find(key);
        if (!v) return def;
        if (v->type == Type::Bool) return v->boolean;
        if (v->type == Type::String)
            return v->str == "true";
        return def;
    }
    const Value* OptObject(const std::string& key) const {
        const Value* v = Find(key);
        return (v && v->IsObject()) ? v : nullptr;
    }
    const Value* OptArray(const std::string& key) const {
        const Value* v = Find(key);
        return (v && v->IsArray()) ? v : nullptr;
    }
};

class Parser {
public:
    explicit Parser(const std::string& text) : s_(text) {}

    bool Parse(Value& out) {
        SkipWs();
        if (!ParseValue(out)) return false;
        SkipWs();
        return pos_ == s_.size();
    }

private:
    void SkipWs() {
        while (pos_ < s_.size()) {
            char c = s_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') ++pos_;
            else break;
        }
    }
    bool Consume(char c) {
        if (pos_ < s_.size() && s_[pos_] == c) { ++pos_; return true; }
        return false;
    }
    bool ParseValue(Value& out) {
        if (pos_ >= s_.size()) return false;
        char c = s_[pos_];
        switch (c) {
            case '{': return ParseObject(out);
            case '[': return ParseArray(out);
            case '"':
                out.type = Value::Type::String;
                return ParseString(out.str);
            case 't':
                if (s_.compare(pos_, 4, "true") == 0) {
                    pos_ += 4; out.type = Value::Type::Bool; out.boolean = true;
                    return true;
                }
                return false;
            case 'f':
                if (s_.compare(pos_, 5, "false") == 0) {
                    pos_ += 5; out.type = Value::Type::Bool; out.boolean = false;
                    return true;
                }
                return false;
            case 'n':
                if (s_.compare(pos_, 4, "null") == 0) {
                    pos_ += 4; out.type = Value::Type::Null;
                    return true;
                }
                return false;
            default:
                return ParseNumber(out);
        }
    }
    bool ParseObject(Value& out) {
        out.type = Value::Type::Object;
        ++pos_;
        SkipWs();
        if (Consume('}')) return true;
        for (;;) {
            SkipWs();
            std::string key;
            if (!ParseString(key)) return false;
            SkipWs();
            if (!Consume(':')) return false;
            SkipWs();
            Value v;
            if (!ParseValue(v)) return false;
            out.object.emplace_back(std::move(key), std::move(v));
            SkipWs();
            if (Consume('}')) return true;
            if (!Consume(',')) return false;
        }
    }
    bool ParseArray(Value& out) {
        out.type = Value::Type::Array;
        ++pos_;
        SkipWs();
        if (Consume(']')) return true;
        for (;;) {
            SkipWs();
            Value v;
            if (!ParseValue(v)) return false;
            out.array.push_back(std::move(v));
            SkipWs();
            if (Consume(']')) return true;
            if (!Consume(',')) return false;
        }
    }
    static void AppendUtf8(std::string& out, uint32_t cp) {
        if (cp < 0x80) {
            out += (char)cp;
        } else if (cp < 0x800) {
            out += (char)(0xC0 | (cp >> 6));
            out += (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += (char)(0xE0 | (cp >> 12));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        } else {
            out += (char)(0xF0 | (cp >> 18));
            out += (char)(0x80 | ((cp >> 12) & 0x3F));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        }
    }
    bool ParseHex4(uint32_t& out) {
        if (pos_ + 4 > s_.size()) return false;
        uint32_t v = 0;
        for (int i = 0; i < 4; ++i) {
            char c = s_[pos_++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (uint32_t)(c - '0');
            else if (c >= 'a' && c <= 'f') v |= (uint32_t)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= (uint32_t)(c - 'A' + 10);
            else return false;
        }
        out = v;
        return true;
    }
    bool ParseString(std::string& out) {
        if (!Consume('"')) return false;
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos_ >= s_.size()) return false;
                char e = s_[pos_++];
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        uint32_t cp;
                        if (!ParseHex4(cp)) return false;
                        if (cp >= 0xD800 && cp <= 0xDBFF &&
                            pos_ + 6 <= s_.size() && s_[pos_] == '\\' &&
                            s_[pos_ + 1] == 'u') {
                            size_t save = pos_;
                            pos_ += 2;
                            uint32_t lo;
                            if (ParseHex4(lo) && lo >= 0xDC00 && lo <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) +
                                     (lo - 0xDC00);
                            } else {
                                pos_ = save;
                            }
                        }
                        AppendUtf8(out, cp);
                        break;
                    }
                    default: return false;
                }
            } else {
                out += c;
            }
        }
        return false;
    }
    bool ParseNumber(Value& out) {
        size_t start = pos_;
        if (pos_ < s_.size() && s_[pos_] == '-') ++pos_;
        bool any = false;
        while (pos_ < s_.size()) {
            char c = s_[pos_];
            if ((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E' ||
                c == '+' || c == '-') {
                ++pos_; any = true;
            } else break;
        }
        if (!any) return false;
        try {
            out.number = std::stod(s_.substr(start, pos_ - start));
        } catch (...) {
            return false;
        }
        out.type = Value::Type::Number;
        return true;
    }

    const std::string& s_;
    size_t pos_ = 0;
};

inline bool Parse(const std::string& text, Value& out) {
    return Parser(text).Parse(out);
}

}
