#include "clientfwd.hpp"

#include <csignal>
#include <cstdlib>
#include <boost/thread.hpp>

#ifdef _POSIX
void signal_handler(int sig) {
    if(sig == SIGINT || sig == SIGTERM) {
        shall_run.store(false);
    }
}
#elif defined(_WIN32)
#include <windows.h>
BOOL WINAPI ConsoleCtrlHandler(DWORD dwCtrlType) {
    switch(dwCtrlType) {
        case CTRL_C_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
        case CTRL_BREAK_EVENT: {
            shall_run.store(false);
            return TRUE;
        }
        default: {
            return FALSE;
        }
    }
}
#endif

int main(){
#ifdef _POSIX
    std::signal(SIGTERM, signal_handler);
    std::signal(SIGINT, signal_handler);
#elif defined(_WIN32)
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
#endif
    init();
    shall_run.store(true);
    connector_thread = new boost::thread(connector);
    window_opener_thread = new boost::thread(window_opener);
    message_show_thread = new boost::thread(message_show);
    logger << "Threads started! " << std::endl;
    connector_thread->join();
    window_opener_thread->join();
    message_show_thread->join();
    logger << "Threads Stopped. " << std::endl;
    destroy();
    return 0;
}