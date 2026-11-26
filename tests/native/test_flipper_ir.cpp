#include "core/FlipperIr.h"
#include <algorithm>
#include <cassert>
#include <iostream>

struct Input {
    std::string bytes;
    size_t pos = 0;
    int read(uint8_t* out, size_t count) {
        size_t n = std::min(count, bytes.size() - pos);
        std::memcpy(out, bytes.data() + pos, n);
        pos += n;
        return static_cast<int>(n);
    }
};
const std::string header = "Filetype: IR signals file\r\nVersion: 1\r\n#\r\n";
const std::string raw = "type: raw\nfrequency: 38123\nduty_cycle: 0.42\ndata: ";
const std::string parsed = "type: parsed\r\nprotocol: SIRC20\r\naddress: 01 02 00 00\r\ncommand: 2A 00 00 00\r\n";

int main() {
    using namespace FlipperIr;
    std::vector<Key> keys;
    Input input;
    input.bytes = header + "name: Button1\r\n" + parsed + "#\r\nname: Bad\ntype: parsed\nprotocol: Unknown\naddress: 00 00 00 00\ncommand: 01 00 00 00\n";
    for (int i = 3; i <= 12; ++i) input.bytes += "name: Button" + std::to_string(i) + "\n" + raw + "9000 4500 560\n";
    assert(!index(input, input.bytes.size(), keys));
    assert(keys.size() == 12 && keys.back().name == "Button12");
    Signal sirc, bad, pulse;
    input.pos = keys[0].start;
    assert(!read(input, keys[0], sirc) && sirc.address == 513 && sirc.command == 42);
    input.pos = keys[1].start;
    assert(read(input, keys[1], bad));
    input.pos = keys[11].start;
    assert(!read(input, keys[11], pulse));
    assert(pulse.hz == 38123 && pulse.duty == .42f && pulse.durations == std::vector<uint32_t>({9000,4500,560}));
    auto validButton = [&](const std::string& body) {
        input.bytes = body; input.pos = 0;
        Key key{"key",0,static_cast<uint32_t>(body.size())};
        Signal signal;
        return read(input, key, signal) == nullptr;
    };
    assert(!validButton(raw + "500000 1"));
    assert(!validButton(raw + "12x"));
    assert(!validButton(raw + "0"));
    assert(!validButton("type: raw\nfrequency: 38\nduty_cycle: 0.33\ndata: 100"));
    assert(!validButton("type: raw\nfrequency: 38000\nduty_cycle: nan\ndata: 100"));
    std::string timings;
    for (size_t i = 0; i < MaxTimings; ++i) timings += "1 ";
    assert(validButton(raw + timings));
    assert(!validButton(raw + timings + "1"));
    assert(!validButton(parsed + "address: FF 00 00 00"));
    input.bytes = "Filetype: IR library file\nVersion: 1\nname: x\n"; input.pos = 0;
    assert(index(input, input.bytes.size(), keys));
    input.bytes = header;
    for (size_t i = 0; i <= MaxKeys; ++i) input.bytes += "name: x\n";
    input.pos = 0;
    assert(index(input, input.bytes.size(), keys));
    uint32_t value;
    assert(littleEndian("01 02 03 FE",value) && value == 0xfe030201u);
    assert(!littleEndian("1 02 03 FE",value) && !littleEndian("AB 12",value));
    std::cout << "PASS: mixed signals, offsets, little endian, RAW limits, malformed files\n";
}
