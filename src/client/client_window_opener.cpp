#include "clientfwd.hpp"

#include <boost/chrono.hpp>
#include <boost/thread.hpp>

#ifdef __WIN32
#include <windows.h>
void window_opener() {
    while(shall_run) {
        bool is_active = GetForegroundWindow() == hWnd;
        if (is_active && GetAsyncKeyState('W') & 0x8000) {
            HANDLE hRead, hWrite;
            SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
            CreatePipe(&hRead, &hWrite, &sa, 0);
            SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

            STARTUPINFOW si = { sizeof(si) };
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdError = hWrite;  // 只重定向 stderr

            wchar_t client_input[] = L"client_input.exe";
            PROCESS_INFORMATION pi;
            BOOL ok = CreateProcessW(
                NULL, client_input,
                NULL, NULL, TRUE,
                CREATE_NEW_CONSOLE,  
                NULL, NULL, &si, &pi
            );
            CloseHandle(hWrite);

            char buf[1028];
            std::string result; // utf-8 encoded
            if (ok) {
                DWORD read;
                while (ReadFile(hRead, buf, 1024, &read, NULL) && read > 0) {
                    result.append(buf, buf + read);
                }
                WaitForSingleObject(pi.hProcess, INFINITE);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }
            CloseHandle(hRead);
            wtq_mtx.lock();
            waiting_queue.push({'S', cvt_u8_u16(result)});
            wtq_mtx.unlock();
        } else if (is_active && GetAsyncKeyState('Q') & 0x8000) {
            HANDLE hRead, hWrite;
            SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
            CreatePipe(&hRead, &hWrite, &sa, 0);
            SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

            STARTUPINFOW si = { sizeof(si) };
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdError = hWrite;  // 只重定向 stderr

            wchar_t client_input[] = L"client_input.exe";
            PROCESS_INFORMATION pi;
            BOOL ok = CreateProcessW(
                NULL, client_input,
                NULL, NULL, TRUE,
                CREATE_NEW_CONSOLE,  
                NULL, NULL, &si, &pi
            );
            CloseHandle(hWrite);

            char buf[1028];
            std::string result; // utf-8 encoded
            if (ok) {
                DWORD read;
                while (ReadFile(hRead, buf, 1024, &read, NULL) && read > 0) {
                    result.append(buf, buf + read);
                }
                WaitForSingleObject(pi.hProcess, INFINITE);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }
            CloseHandle(hRead);
            if(result.size() > 0 && result.size() <= 128) {
                wtq_mtx.lock(); 
                waiting_queue.push({'N', cvt_u8_u16(result)});
                wtq_mtx.unlock();
            }
        } else if (is_active && GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            shall_run = false;
        } else {
            boost::this_thread::sleep_for(boost::chrono::milliseconds(100));
        }
    }
}
#endif