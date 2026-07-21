#include "clientfwd.hpp"

#include <thread>
#include <chrono>
#include <boost/chrono.hpp>
#include <boost/thread.hpp>

#ifdef _WIN32
#include <windows.h>

constexpr byte get_none = 0;
constexpr byte get_stdout = 1;
constexpr byte get_stderr = 2;

std::string open_window(std::wstring args, byte status) {
    HANDLE hRead, hWrite;
    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    CreatePipe(&hRead, &hWrite, &sa, 0);
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESTDHANDLES;
    if(status == 1) si.hStdOutput = hWrite;
    else if(status == 2) si.hStdError = hWrite;

    PROCESS_INFORMATION pi;
    BOOL ok = CreateProcessW(
        NULL, args.data(),
        NULL, NULL, TRUE,
        CREATE_NEW_CONSOLE,  
        NULL, NULL, &si, &pi
    );
    CloseHandle(hWrite);
    
    std::string result; // utf-8 encoded
    if (ok) {
        if(status) {
            char buf[1028];
            DWORD read;
            while (ReadFile(hRead, buf, 1024, &read, NULL) && read > 0) {
                result.append(buf, buf + read);
            }
        }
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
    CloseHandle(hRead);

    return result;
}

byte states[256]; // & 4 -> key up, & 2 -> key down,  & 1 -> is down

void update_keys(byte* state_list) {
    for(size_t key = 0; key < 256; ++key) {
        state_list[key] &= 1;
        if(GetAsyncKeyState(key) & 0x8000) {
            if(!state_list[key]) state_list[key] |= 2;
            state_list[key] |= 1;
        } else {
            if(state_list[key]) state_list[key] |= 4;
            state_list[key] &= 0xFE;
        }
    }
}

void window_opener() {
    while(!ready.load()) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    update_keys(states);
    while(shall_run.load()) {
        bool is_active = GetForegroundWindow() == hWnd;
        update_keys(states);
        if (is_active && (states['W'] & 2)) {
            std::string result = open_window(L"client_input", get_stderr);
            wtq_mtx.lock();
            waiting_queue.push({'S', cvt_u8_u16(result)});
            wtq_mtx.unlock();
        } else if (is_active && GetAsyncKeyState('Q') & 0x8000) {
            std::string result = open_window(L"client_input", get_stderr);
            if(result.size() > 0 && result.size() <= 128) {
                wtq_mtx.lock(); 
                waiting_queue.push({'N', cvt_u8_u16(result)});
                wtq_mtx.unlock();
            }
        } else if (is_active && (states['R'] & 2)) { // register
            std::string name = open_window(L"client_input --ascii-only", get_stderr);
            std::string pass = open_window(L"client_input --secret --ascii-only", get_stderr);
            std::string pass_chk = open_window(L"client_input --secret --ascii-only", get_stderr);
            if(pass != pass_chk) {
                open_window(L"info client.operation.register.password_unmatch " + cvt_u8_u16(lang), get_none);
            } else {
                qword id = mt();
                size_t name_size = name.length();
                size_t pass_size = pass.length();
                std::vector<byte> info;
                info.insert(info.end(), {
                    static_cast<byte>(name_size >> 56),
                    static_cast<byte>(name_size >> 48),
                    static_cast<byte>(name_size >> 40),
                    static_cast<byte>(name_size >> 32),
                    static_cast<byte>(name_size >> 24),
                    static_cast<byte>(name_size >> 16),
                    static_cast<byte>(name_size >> 8),
                    static_cast<byte>(name_size)
                });
                info.insert(info.end(), name.begin(), name.end());
                info.insert(info.end(), {
                    static_cast<byte>(pass_size >> 56),
                    static_cast<byte>(pass_size >> 48),
                    static_cast<byte>(pass_size >> 40),
                    static_cast<byte>(pass_size >> 32),
                    static_cast<byte>(pass_size >> 24),
                    static_cast<byte>(pass_size >> 16),
                    static_cast<byte>(pass_size >> 8),
                    static_cast<byte>(pass_size)
                });
                info.insert(info.end(), pass.begin(), pass.end());
                req_mtx.lock();
                request_queue.push({'R', info, id});
                req_mtx.unlock();
                request result;
                while(true) {
                    rtq_mtx.lock();
                    if(return_queue.count(id)) {
                        result = return_queue[id];
                        return_queue.erase(id);
                        break;
                    }
                    rtq_mtx.unlock();
                    boost::this_thread::sleep_for(boost::chrono::milliseconds(10));
                }
                rtq_mtx.unlock();
                if(result.type == 'Y') open_window(L"info client.operation.register.success " + cvt_u8_u16(lang), get_none);
                else if(result.type == 'C') open_window(L"info client.operation.register.name_collision " + cvt_u8_u16(lang), get_none);
            }
        } else if (is_active && (states['E'] & 2)) { // login
            std::string name = open_window(L"client_input --ascii-only", get_stderr);
            std::string pass = open_window(L"client_input --secret --ascii-only", get_stderr);
            qword id = mt();
            size_t name_size = name.length();
            size_t pass_size = pass.length();
            std::vector<byte> info;
            info.insert(info.end(), {
                static_cast<byte>(name_size >> 56),
                static_cast<byte>(name_size >> 48),
                static_cast<byte>(name_size >> 40),
                static_cast<byte>(name_size >> 32),
                static_cast<byte>(name_size >> 24),
                static_cast<byte>(name_size >> 16),
                static_cast<byte>(name_size >> 8),
                static_cast<byte>(name_size)
            });
            info.insert(info.end(), name.begin(), name.end());
            info.insert(info.end(), {
                static_cast<byte>(pass_size >> 56),
                static_cast<byte>(pass_size >> 48),
                static_cast<byte>(pass_size >> 40),
                static_cast<byte>(pass_size >> 32),
                static_cast<byte>(pass_size >> 24),
                static_cast<byte>(pass_size >> 16),
                static_cast<byte>(pass_size >> 8),
                static_cast<byte>(pass_size)
            });
            info.insert(info.end(), pass.begin(), pass.end());
            req_mtx.lock();
            request_queue.push({'L', info, id});
            req_mtx.unlock();
            request result;
            while(true) {
                rtq_mtx.lock();
                if(return_queue.count(id)) {
                    result = return_queue[id];
                    return_queue.erase(id);
                    break;
                }
                rtq_mtx.unlock();
                boost::this_thread::sleep_for(boost::chrono::milliseconds(10));
            }
            rtq_mtx.unlock();
            if(result.type == 'Y') open_window(L"info client.operation.login.success " + cvt_u8_u16(lang), get_none);
            else if(result.type == 'U') open_window(L"info client.operation.login.unregistered_name " + cvt_u8_u16(lang), get_none);
            else if(result.type == 'W') open_window(L"info client.operation.login.wrong_password " + cvt_u8_u16(lang), get_none);
        } else if (is_active && (states['O'] & 2)) { // logout
            qword id = mt();
            request result;
            rtq_mtx.lock();
            request_queue.push({'O', std::vector<byte>(), id});
            rtq_mtx.unlock();
            while(true) {
                rtq_mtx.lock();
                if(return_queue.count(id)) {
                    result = return_queue[id];
                    return_queue.erase(id);
                    break;
                }
                rtq_mtx.unlock();
                boost::this_thread::sleep_for(boost::chrono::milliseconds(10));
            }
            if(result.type == 'Y') open_window(L"info client.operation.logout.success " + cvt_u8_u16(lang), get_none);
            else if(result.type == 'U') open_window(L"info client.operation.logout.not_logged_in " + cvt_u8_u16(lang), get_none);
        } else if (is_active && (states[VK_ESCAPE] & 2)) {
            shall_run = false;
        } else {
            boost::this_thread::sleep_for(boost::chrono::milliseconds(100));
        }
    }
}
#endif