#ifndef __CLIENT_FWD_HPP
#define __CLIENT_FWD_HPP

#ifdef __WIN32
#define WIN32_LEAN_AND_MEAN
#endif

#include <fstream>
#include <mutex>
#include <queue>
#include <boost/atomic.hpp>
#include "../utils/type_definitions.hpp"
#include "../utils/utf_cvt.hpp"
#include "../utils/json_parse.hpp"

struct info{
    char type; // G:get S:send N:set_name
    std::wstring message;
    std::vector<byte> toMessage() const { // encode utf-8
        std::string temp = type + cvt_u16_u8(message);
        return {temp.begin(), temp.end()};
    }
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

// connections
extern const std::string server_ip;
extern const std::string server_port;

// logs
extern std::ofstream logger;

// settings
extern const char settings_route[];
extern std::string settings;
extern json::dict settings_json;

// mutexes and queues
extern std::mutex wtq_mtx;
extern std::queue<info> waiting_queue;
extern std::mutex msg_mtx;
extern std::queue<message> message_queue;

// windows utils
#ifdef __WIN32
#include <windows.h>
extern HANDLE hOut;
extern HWND hWnd;
#endif

#endif // __CLIENT_FWD_HPP