#include "utf_cvt.hpp"

#include <stdexcept>
#include <string>
#include <cstddef>
#include <cstdint>

std::string cvt_u16_u8(std::wstring ws) {
    std::uint32_t tmp;
    std::string ret;
    auto deal_utf_32 = [&](std::uint32_t code){
        if(code < 0x0080) {
            ret.push_back(code);
        } else if (code < 0x0800) {
            ret.push_back(0xC0 | ((code >> 6) & 0x1F));
            ret.push_back(0x80 | (code & 0x3F));
        } else if (code < 0x10000) {
            ret.push_back(0xE0 | ((code >> 12) & 0x0F));
            ret.push_back(0x80 | ((code >> 6) & 0x3F));
            ret.push_back(0x80 | (code & 0x3F));
        } else {
            ret.push_back(0xF0 | ((code >> 18) & 0x07));
            ret.push_back(0x80 | ((code >> 12) & 0x3F));
            ret.push_back(0x80 | ((code >> 6) & 0x3F));
            ret.push_back(0x80 | (code & 0x3F));
        }
    };
    for(wchar_t wc : ws) {
        if((wc & 0xF800) == 0xD800) {
            if(tmp) {
                if((wc & 0xFC00) == 0xDC00) {
                    tmp <<= 10;
                    tmp |= wc & 0x07FF;
                    tmp += 0x10000;
                    deal_utf_32(tmp);
                    tmp = 0;
                } else throw std::runtime_error("Invalid UTF-16 Sequence!");
            } else {
                if((wc & 0xFC00) == 0xD800) {
                    tmp |= wc & 0x07FF;
                } else throw std::runtime_error("Invalid UTF-16 Sequence!");
            }
        } else {
            deal_utf_32(wc);
        }
    }
    return ret;
}

std::wstring cvt_u8_u16(std::string ws) {
    std::uint32_t tmp;
    size_t rest_byte = 0;
    std::wstring ret;
    auto deal_utf_32 = [&](std::uint32_t code){
        if((code & 0xF800) == 0xD800) throw std::runtime_error("Invalid UTF-8 Sequence!");
        else {
            if(code < 0x10000) {
                ret.push_back(code);
            } else {
                code -= 0x10000;
                ret.push_back(0xD800 | ((code >> 10) & 0x07FF));
                ret.push_back(0xDC00 | (code & 0x07FF));
            }
        }
    };
    for(char wc : ws) {
        if(!rest_byte) {
            tmp = 0;
            if((wc & 0x80) == 0x00) {
                tmp |= wc&0x7F;
            } else if ((wc & 0xE0) == 0xC0) {
                tmp |= wc&0x1F;
                rest_byte = 1;
            } else if ((wc & 0xF0) == 0xE0) {
                tmp |= wc&0x0F;
                rest_byte = 2;
            } else if ((wc & 0xF8) == 0xF0){
                tmp |= wc&0x07;
                rest_byte = 3;
            } else throw std::runtime_error("Invalid UTF-8 Sequence!");
        } else {
            if((wc & 0xC0) == 0x80) {
                tmp <<= 6;
                tmp |= wc&0x7F;
                rest_byte--;
            } else throw std::runtime_error("Invalid UTF-8 Sequence!");
        }
        if(!rest_byte) {
            deal_utf_32(tmp);
        }
    }
    return ret;
}
