#ifndef __UTF_CVT_HPP
#define __UTF_CVT_HPP

#include <string>

std::string cvt_u16_u8(std::wstring ws);
std::wstring cvt_u8_u16(std::string ws);

#endif // __UTF_CVT_HPP