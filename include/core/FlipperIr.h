#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>

// Flipper IR signals file, version 1. Offsets are absolute byte positions.
namespace FlipperIr {
constexpr size_t MaxBytes = 256 * 1024, MaxKeys = 128, MaxTimings = 1024;
struct Key { std::string name; uint32_t start, end; };
struct Signal {
    std::string protocol;
    uint32_t address = 0, command = 0, hz = 0;
    float duty = 0;
    std::vector<uint32_t> durations;
};

// The source supplies read(uint8_t*, size_t) and starts at the specified offset.
template<class Source> class Lines {
    Source& source;
    uint32_t end;
    uint8_t buffer[256];
    size_t at = 0, used = 0;
public:
    uint32_t position;
    Lines(Source& source, uint32_t start, uint32_t end) : source(source), end(end), position(start) {}
    bool next(std::string& line, size_t limit) {
        line.clear();
        while (position < end) {
            if (at == used) {
                size_t wanted = end - position;
                if (wanted > sizeof(buffer)) wanted = sizeof(buffer);
                int n = source.read(buffer, wanted);
                if (n <= 0) return false;
                at = 0; used = n;
            }
            char c = buffer[at++];
            ++position;
            if (c == '\n') break;
            if (line.size() <= limit) line.push_back(c); // one extra byte marks overflow
        }
        return true;
    }
};
inline void trim(std::string& s) {
    auto last = s.find_last_not_of(" \t\r");
    if (last == std::string::npos) { s.clear(); return; }
    s.erase(last + 1);
    s.erase(0, s.find_first_not_of(" \t\r"));
}
inline bool split(std::string& s, std::string& field) {
    auto sep = s.find(':');
    if (sep == std::string::npos) return false;
    field = s.substr(0, sep); trim(field);
    s.erase(0, sep + 1); trim(s);
    return true;
}
template<class Source> const char* index(Source& file, size_t bytes, std::vector<Key>& keys) {
    keys.clear();
    if (bytes > MaxBytes) return "IR file exceeds 256 KB";
    Lines<Source> lines(file, 0, bytes);
    std::string line, field;
    bool type = false, version = false;
    while (lines.position < bytes) {
        const auto offset = lines.position;
        if (!lines.next(line, 128)) return "SD read failed";
        const bool truncated = line.size() > 128;
        if (!split(line, field)) continue;
        if (field == "name") {
            if (!type || !version) return "Expected IR signals file v1";
            if (keys.size() == MaxKeys) return "IR file exceeds 128 buttons";
            if (!keys.empty()) keys.back().end = offset;
            keys.push_back({line.substr(0, 40), lines.position, static_cast<uint32_t>(bytes)});
        } else if (keys.empty()) {
            if (field == "Filetype") type = !truncated && line == "IR signals file";
            if (field == "Version") version = !truncated && line == "1";
        }
    }
    return keys.empty() ? "No IR buttons found" : nullptr;
}
inline int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
inline bool littleEndian(const std::string& s, uint32_t& value) {
    const char* p = s.c_str();
    value = 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (!p[0] || !p[1]) return false;
        int hi = hexDigit(p[0]), lo = hexDigit(p[1]);
        if (hi < 0 || lo < 0) return false;
        value |= static_cast<uint32_t>(hi * 16 + lo) << (8 * i);
        p += 2;
        if (i < 3 && *p != ' ' && *p != '\t') return false;
        while (*p == ' ' || *p == '\t') ++p;
    }
    return !*p;
}
inline bool decimal(const char*& p, uint32_t limit, uint32_t& value) {
    value = 0;
    if (*p < '0' || *p > '9') return false;
    while (*p >= '0' && *p <= '9') {
        value = value * 10 + (*p++ - '0');
        if (value > limit) return false;
    }
    return true;
}
template<class Source> const char* read(Source& file, const Key& key, Signal& out) {
    Lines<Source> lines(file, key.start, key.end);
    std::string line, field, type;
    unsigned fields = 0;
    while (lines.position < key.end) {
        if (!lines.next(line, 8192)) return "SD read failed";
        if (line.size() > 8192) return "IR line too long";
        trim(line);
        if (line.empty() || line.front() == '#') continue;
        if (!split(line, field) || line.find('\0') != std::string::npos) return "Invalid IR field";
        const char* p = line.c_str();
        unsigned bit;
        if (field == "type") { bit = 1; type = line; }
        else if (field == "protocol") { bit = 2; out.protocol = line; }
        else if (field == "address") { bit = 4; if (!littleEndian(line,out.address)) return "Invalid IR address"; }
        else if (field == "command") { bit = 8; if (!littleEndian(line,out.command)) return "Invalid IR command"; }
        else if (field == "frequency") {
            bit = 16;
            if (!decimal(p,60000,out.hz) || *p || out.hz < 30000) return "RAW requires 30-60 kHz";
        } else if (field == "duty_cycle") {
            bit = 32;
            char* end = nullptr; out.duty = std::strtof(p,&end);
            if (*end || !(out.duty > 0 && out.duty <= 1)) return "Invalid RAW duty cycle";
        } else if (field == "data") {
            bit = 64;
            uint32_t total = 0, duration;
            while (*p) {
                if (!decimal(p,500000,duration) || !duration || out.durations.size() >= MaxTimings)
                    return "Invalid/too long RAW data";
                total += duration;
                if (total > 500000) return "RAW duration exceeds 0.5 s";
                out.durations.push_back(duration);
                if (*p && *p != ' ' && *p != '\t') return "Invalid RAW timing";
                while (*p == ' ' || *p == '\t') ++p;
            }
        } else continue;
        if (fields & bit) return "Duplicate IR field";
        fields |= bit;
    }
    if (type == "raw" && fields == (1|16|32|64) && !out.durations.empty()) return nullptr;
    if (type != "parsed" || fields != 15) return "Incomplete IR button";
    if (out.protocol == "NEC" || out.protocol == "Samsung32")
        return out.address <= 255 && out.command <= 255 ? nullptr : "IR value out of range";
    if (out.protocol == "SIRC" || out.protocol == "SIRC15" || out.protocol == "SIRC20") {
        uint32_t maxAddress = out.protocol == "SIRC" ? 31 : out.protocol == "SIRC15" ? 255 : 8191;
        return out.address <= maxAddress && out.command <= 127 ? nullptr : "IR value out of range";
    }
    return "Unsupported IR protocol";
}
}
