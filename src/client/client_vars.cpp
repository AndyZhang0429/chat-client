#include "clientfwd.hpp"

// control
boost::atomic_bool shall_run = true;

// connections
const std::string server_ip = "6.101.89.125";
const std::string server_port = "9826";

// logs
std::ofstream logger("client_log"
    + std::to_string(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count()
    )
    + ".log"
);

// settings
const char settings_route[] = "settings.json";
std::string settings;
json::dict settings_json;

// mutexes and queues
std::mutex wtq_mtx;
std::queue<info> waiting_queue;
std::mutex msg_mtx;
std::queue<message> message_queue;

// windows utils
#ifdef __WIN32
HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
HWND hWnd = GetConsoleWindow();
#endif