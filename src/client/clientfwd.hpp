#ifndef __CLIENT_FWD_HPP
#define __CLIENT_FWD_HPP

#ifdef __WIN32
#define WIN32_LEAN_AND_MEAN
#endif

#include <fstream>
#include <mutex>
#include <queue>
#include <random>
#include <boost/atomic.hpp>
#include <boost/thread.hpp>
#include "../utils/type_definitions.hpp"
#include "../utils/utf_cvt.hpp"
#include "../utils/json_parse.hpp"

struct info{
    char type; // G:get S:send N:set_name O:logout
    std::wstring message;
    std::vector<byte> toMessage() const { // encode utf-8
        std::string temp = type + cvt_u16_u8(message);
        return {temp.begin(), temp.end()};
    }
};

struct request{
    char type; // R:register L:login
    std::vector<byte> info;
    qword id;
};

struct message {
    std::wstring sender;
    std::wstring content;
};

void window_opener();
void message_show();
void connector();
void init();
void destroy();

// control
extern boost::atomic_bool shall_run;
extern boost::atomic_bool ready;
extern boost::atomic_uint64_t id;

// connections
extern std::string server_ip;
extern std::string server_port;

// logs
extern std::ofstream logger;

// settings
extern const char settings_route[];
extern std::string settings;
extern json::dict settings_json;

// language
extern std::string lang;

// mutexes and queues
extern std::mutex wtq_mtx;
extern std::queue<info> waiting_queue;
extern std::mutex req_mtx;
extern std::queue<request> request_queue;
extern std::mutex msg_mtx;
extern std::queue<message> message_queue;
extern std::mutex rtq_mtx;
extern std::map<qword, request> return_queue;

// windows utils
#ifdef _WIN32
#include <windows.h>
extern HANDLE hOut;
extern HWND hWnd;
#endif

// utils
extern std::random_device rd;
extern std::mt19937_64 mt;

// threads
extern boost::thread* connector_thread;
extern boost::thread* window_opener_thread;
extern boost::thread* message_show_thread;

#endif // __CLIENT_FWD_HPP