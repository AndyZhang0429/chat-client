#include "clientfwd.hpp"


#include <thread>
#include <chrono>
#include <boost/chrono.hpp>
#include <boost/thread.hpp>

#ifdef _WIN32
#include <windows.h>
void message_show() {
    while(!ready.load()) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    while(shall_run.load()) {
        msg_mtx.lock(); 
        if(message_queue.size()) {
            message msg = message_queue.front();
            message_queue.pop();
            msg_mtx.unlock();
            WriteConsoleW(hOut, (L"[" + msg.sender + L"]\n").c_str(), msg.sender.length() + 3, nullptr, nullptr);
            WriteConsoleW(hOut, (msg.content + L"\n").c_str(), msg.content.length() + 1, nullptr, nullptr);
        } else {
            msg_mtx.unlock();
            boost::this_thread::sleep_for(boost::chrono::milliseconds(50));
        }
    }
}
#endif