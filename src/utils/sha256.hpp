#ifndef __SHA256_HPP
#define __SHA256_HPP

#include <cstdint>
#include <string>
#include <vector>
#include "type_definitions.hpp"

namespace sha256 {
    const dword K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };
    std::string hex_of(std::vector<byte> bytes, bool capital = false) {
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
    std::string hex_of(std::string s, bool capital = false) {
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
    std::string bytes_to_string(std::vector<byte> bytes) {
        return std::string(bytes.begin(), bytes.end());
    }
    std::vector<byte> string_to_byte(std::string bytes) {
        return std::vector<byte>(bytes.begin(), bytes.end());
    }
    class sha256 {
        public:
            sha256() = default;
            sha256(const sha256& other) = delete;
            void reset() {
                if(is_reset) return;
                H[0] = 0x6a09e667;
                H[1] = 0xbb67ae85;
                H[2] = 0x3c6ef372;
                H[3] = 0xa54ff53a;
                H[4] = 0x510e527f;
                H[5] = 0x9b05688c;
                H[6] = 0x1f83d9ab;
                H[7] = 0x5be0cd19;
                content.clear();
                is_reset = true;
            }
            void append(const std::string &s) {
                is_reset = false;
                content.insert(content.end(), s.begin(), s.end());
            }
            void append(const std::vector<byte> &bytes) {
                is_reset = false;
                content.insert(content.end(), bytes.begin(), bytes.end());
            }
            std::vector<byte> calculate() {
                is_reset = false;
                std::vector<std::vector<byte>> preprocessed = __preprocess();
                std::vector<std::vector<dword>> reblocked = __reblock(preprocessed);
                for(std::vector<dword> block : reblocked) {
                    __digest(block);
                }
                return __final();
            }
            ~sha256() = default;
        private:
            bool is_reset = true;
            std::vector<byte> content;
            std::vector<std::vector<byte>> __preprocess() {
                std::vector<std::vector<byte>> ret;
                std::vector<byte> block;
                for(byte c : content) {
                    block.push_back(static_cast<byte>(c));
                    if(block.size() == 64) {
                        ret.push_back(block); 
                        block.clear();
                    }
                }

                byte append = 0x80;
                while(block.size() % 64 != 56) {
                    block.push_back(append);
                    append ^= append;
                    if(block.size() == 64) {
                        ret.push_back(block); 
                        block.clear();
                    }
                }
                std::size_t size = content.size() << 3;
                block.push_back(static_cast<byte>(size >> 56));
                block.push_back(static_cast<byte>(size >> 48));
                block.push_back(static_cast<byte>(size >> 40));
                block.push_back(static_cast<byte>(size >> 32));
                block.push_back(static_cast<byte>(size >> 24));
                block.push_back(static_cast<byte>(size >> 16));
                block.push_back(static_cast<byte>(size >> 8));
                block.push_back(static_cast<byte>(size));
                ret.push_back(block); 
                block.clear();
                return ret;
            }
            std::vector<std::vector<dword>> __reblock(std::vector<std::vector<byte>> bytes) {
                std::vector<std::vector<dword>> ret;
                for(std::size_t i = 0; i < bytes.size(); ++i) {
                    std::vector<dword> block;
                    for(std::size_t p = 0; p < 16; ++p) {
                        std::size_t tmp = p << 2;
                        block.push_back(
                            static_cast<dword>(bytes[i][tmp]) << 24 |
                            static_cast<dword>(bytes[i][tmp | 1]) << 16 |
                            static_cast<dword>(bytes[i][tmp | 2]) << 8 |
                            static_cast<dword>(bytes[i][tmp | 3])
                        );
                    }
                    ret.push_back(block);
                }
                return ret;
            }
            void __digest(std::vector<dword> block) {
                dword w[64];
                for(size_t i = 0; i < 16; i++) {
                    w[i] = block[i];
                }
                for(size_t i = 16; i < 64; i++) {
                    w[i] = __s1(w[i - 2]) + w[i - 7] + __s0(w[i - 15]) + w[i - 16];
                }
                dword a = H[0], b = H[1], c = H[2], d = H[3], e = H[4], f = H[5], g = H[6], h = H[7];
                for(size_t i = 0; i < 64; i++) {
                    dword tmp1 = h + __S1(e) + __ch(e, f, g) + K[i] + w[i],
                          tmp2 = __S0(a) + __maj(a, b, c);
                    h = g; g = f; f = e; e = d + tmp1;
                    d = c; c = b; b = a; a = tmp1 + tmp2;
                }
                H[0] += a; H[1] += b; H[2] += c; H[3] += d;
                H[4] += e; H[5] += f; H[6] += g; H[7] += h;
            }
            std::vector<byte> __final() {
                std::vector<byte> ret;
                for(std::size_t p = 0; p < 8; ++p) {
                    ret.push_back(static_cast<byte>(H[p] >> 24));
                    ret.push_back(static_cast<byte>(H[p] >> 16));
                    ret.push_back(static_cast<byte>(H[p] >> 8));
                    ret.push_back(static_cast<byte>(H[p]));
                }
                return ret;
            }
            dword __rotate(dword x, size_t n) {
                return (x >> n) | (x << (32 - n));
            }
            dword __rshift(dword x, size_t n) {
                return x >> n;
            }
            dword __ch(dword x, dword y, dword z) {
                return (x & y) ^ (~x & z);
            }
            dword __maj(dword x, dword y, dword z) {
                return (x & y) ^ (x & z) ^ (y & z);
            }
            dword __S0(dword x) {
                return __rotate(x, 2) ^ __rotate(x, 13) ^ __rotate(x, 22);
            }
            dword __S1(dword x) {
                return __rotate(x, 6) ^ __rotate(x, 11) ^ __rotate(x, 25);
            }
            dword __s0(dword x) {
                return __rotate(x, 7) ^ __rotate(x, 18) ^ __rshift(x, 3);
            }
            dword __s1(dword x) {
                return __rotate(x, 17) ^ __rotate(x, 19) ^ __rshift(x, 10);
            }
            dword H[8] = {
                0x6a09e667,
                0xbb67ae85,
                0x3c6ef372,
                0xa54ff53a,
                0x510e527f,
                0x9b05688c,
                0x1f83d9ab,
                0x5be0cd19,
            };
    };
}

#endif // __SHA256_HPP