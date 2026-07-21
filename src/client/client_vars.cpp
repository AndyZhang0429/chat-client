#include "clientfwd.hpp"

// control
boost::atomic_bool shall_run;
boost::atomic_bool ready;
boost::atomic_uint64_t id;

// connections
std::string server_ip;
std::string server_port;

// logs
std::ofstream logger("log/client_log"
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

//language
std::string lang;

// mutexes and queues
std::mutex wtq_mtx;
std::queue<info> waiting_queue;
std::mutex req_mtx;
std::queue<request> request_queue;
std::mutex msg_mtx;
std::queue<message> message_queue;
std::mutex rtq_mtx;
std::map<qword, request> return_queue;

// windows utils
#ifdef _WIN32
HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
HWND hWnd = GetConsoleWindow();
#endif

// utils
std::random_device rd;
std::mt19937_64 mt(rd());

// threads
boost::thread* connector_thread;
boost::thread* window_opener_thread;
boost::thread* message_show_thread;