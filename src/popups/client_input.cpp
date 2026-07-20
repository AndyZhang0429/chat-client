#include <iostream>
#include <string>
#include <conio.h>
#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include "../utils/utf_cvt.hpp"

#ifdef _WIN32
#include <windows.h>        // windows only

void enableAnsi() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}

HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
COORD coord = {0, 0};

void gotoTopOfBuffer() {
    if(hOut == INVALID_HANDLE_VALUE) return;
    SetConsoleCursorPosition(hOut, coord);
}

std::wstring buf;
std::mutex buf_mtx;
std::wstring new_buf;
std::mutex nbuf_mtx;
std::atomic_bool shall_run = true;
std::atomic_bool shall_update = false;
std::atomic_bool shall_refresh = false;
std::atomic_bool as_secret = false;
std::atomic_bool ignore_unicode = false;

void get_func() {
    while(true){
        wchar_t tmp = _getwch();
        if(tmp == 0 || tmp == 0xE0) {
            auto try_key = [&](const int& key) -> int{
                if (GetAsyncKeyState(key)&0x8000) {
                    wchar_t code = _getwch();
                    // ... do something ... 
                    return 1;
                }
                return 0;
            };
            bool shall_continue = false;
            for(int i = 0x21; i < 0x30; i++) if(try_key(i)) {
                shall_continue = true;
                break;
            }
            for(int i = 0x70; i < 256; i++) if(try_key(i)) {
                shall_continue = true;
                break;
            }
            if(shall_continue) continue;
        }
        if(tmp == 19) break;
        else if(tmp == 8) {
            buf_mtx.lock();
            if(buf.length()) buf.pop_back();
            shall_refresh = true;
            buf_mtx.unlock();
        } else if(tmp >= 32 && tmp < 128 || tmp >= 9 && tmp <= 13 || tmp >= 128 && !ignore_unicode) {
            buf_mtx.lock();
            nbuf_mtx.lock();
            buf += tmp;
            new_buf += tmp;
            shall_update = true;
            buf_mtx.unlock();
            nbuf_mtx.unlock();
        } 
    }
    shall_run = false;
}

void update_func() {
    std::chrono::time_point<std::chrono::steady_clock> last_refresh = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        std::chrono::steady_clock::time_point()
    );
    while(shall_run) {
        std::chrono::time_point<std::chrono::steady_clock> now = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            std::chrono::steady_clock::now()
        );
        if(shall_refresh && std::chrono::duration_cast<std::chrono::milliseconds>(now - last_refresh).count() >= 100) {
            shall_refresh = shall_update = false;
            std::wstring temp_buf;
            wchar_t last = 0;
            buf_mtx.lock();
            for(wchar_t wc : buf) { // a bit too slow
                if(wc != '\n' && last == '\r') temp_buf += L'\n';
                if(wc == '\n' && last != '\r') temp_buf += L'\r';
                if(as_secret) {
                    if(wc != L'\n' || wc != L'\r') {
                        temp_buf += L'*';
                    } else temp_buf += wc;
                } else {
                    temp_buf += wc;
                }
                last = wc;
            }
            buf_mtx.unlock();
            if(last == '\r') temp_buf += L'\n';
            gotoTopOfBuffer();
            WriteConsoleW(hOut, (L"\033[2J\033[3J" + temp_buf).c_str(), 8 + temp_buf.length(), nullptr, nullptr);
            last_refresh = now;
        } else if(shall_update && std::chrono::duration_cast<std::chrono::milliseconds>(now - last_refresh).count() >= 20) {
            shall_update = false;
            std::wstring temp_buf;
            wchar_t last = 0;
            nbuf_mtx.lock();
            for(wchar_t wc : new_buf) {
                if(wc != '\n' && last == '\r') temp_buf += L'\n';
                if(wc == '\n' && last != '\r') temp_buf += L'\r';
                if(as_secret) {
                    if(wc != L'\n' || wc != L'\r') {
                        temp_buf += L'*';
                    } else temp_buf += wc;
                } else {
                    temp_buf += wc;
                }
                last = wc;
            }
            new_buf.clear(); new_buf.shrink_to_fit();
            nbuf_mtx.unlock();
            if(last == '\r') temp_buf += L'\n';
            WriteConsoleW(hOut, temp_buf.c_str(), temp_buf.length(), nullptr, nullptr);
            last_refresh = now;
        }
    }
}
#endif

int main(int argc, char *argv[]){
    for(int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if(arg == "--secret") {
            as_secret = true;
        } else if(arg == "--ascii-only") {
            ignore_unicode = true;
        }
    }
    enableAnsi();
    std::thread get_thread(get_func);
    std::thread update_thread(update_func);
    get_thread.join();
    update_thread.join();
    std::wstring rn_buf;
    wchar_t last = 0;
    for(wchar_t wc : buf) {
        if(wc != '\n' && last == '\r') rn_buf += L'\n';
        if(wc == '\n' && last != '\r') rn_buf += L'\r';
        rn_buf += wc; // a bit too slow
        last = wc;
    }
    if(last == '\r') rn_buf += L'\n';
    std::string utf8_buf = cvt_u16_u8(rn_buf);
    fwrite(utf8_buf.c_str(), 1, utf8_buf.length(), stderr);
    return 0;
}