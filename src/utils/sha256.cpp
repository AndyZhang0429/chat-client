#include "sha256.hpp"

#include "type_definitions.hpp"

std::string sha256::hex_of(std::vector<byte> bytes, bool capital) {
    std::string ret;
    for(byte b : bytes) {
        byte lo = b & 0xF;
        byte hi = b >> 4;
        if(hi > 9) ret += capital ? 'A' + hi - 10 : 'a' + hi - 10;
        else ret += '0' + hi;
        if(lo > 9) ret += capital ? 'A' + lo  - 10: 'a' + lo - 10;
        else ret += '0' + lo;
    }
    return ret;
}
std::string sha256::hex_of(std::string s, bool capital) {
    std::string ret;
    for(char c : s) {
        byte b = static_cast<byte>(c);
        byte lo = b & 0xF;
        byte hi = b >> 4;
        if(hi > 9) ret += capital ? 'A' + hi - 10 : 'a' + hi - 10;
        else ret += '0' + hi;
        if(lo > 9) ret += capital ? 'A' + lo - 10 : 'a' + lo - 10;
        else ret += '0' + lo;
    }
    return ret;
}
std::string sha256::bytes_to_string(std::vector<byte> bytes) {
    return std::string(bytes.begin(), bytes.end());
}
std::vector<byte> sha256::string_to_byte(std::string bytes) {
    return std::vector<byte>(bytes.begin(), bytes.end());
}