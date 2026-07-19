#include <mutex>
#include <queue>
#include <string>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <boost/asio.hpp>
#include <boost/atomic.hpp>
#include <boost/random.hpp>
#include <boost/bind/bind.hpp>
#include <boost/thread.hpp>
#include <boost/smart_ptr.hpp>
#include <boost/atomic.hpp>
#include <boost/process/v1.hpp>
#include <boost/process/v1/windows.hpp>
#include "utils/utf_cvt.hpp"
#include "utils/json_parse.hpp"

using byte = unsigned char; 

boost::atomic_bool shall_run = true;

const std::string server_ip = "6.101.89.125";
// const std::string server_ip = "127.0.0.1";
const std::string server_port = "9826";

std::ofstream logger("client_log"
    + std::to_string(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count()
    )
    + ".log"
);

const char settings_route[] = "settings.json";
std::string settings;
json::dict settings_json;

struct info{
    char type; // G:get S:send N:set_name
    std::wstring message;
    std::vector<byte> toMessage() const { // encode utf-8
        std::string temp = type + cvt_u16_u8(message);
        return {temp.begin(), temp.end()};
    }
};

std::mutex wtq_mtx;
std::queue<info> waiting_queue;

struct message {
    std::wstring sender;
    std::wstring content;
};

std::mutex msg_mtx;
std::queue<message> message_queue;

/**
 * 客户端网络线程函数
 */
void client_thread()
{
    logger << "---- Client Thread " << boost::this_thread::get_id() << " Started" << std::endl;
 
    // Step 1. 创建服务对象
    static boost::asio::io_context stMainService;
 
    // Step 2. 创建地址生成器及生成地址
    boost::asio::ip::tcp::resolver stResolver(stMainService);
    boost::asio::ip::tcp::endpoint stEndpoint = *(stResolver.resolve(server_ip, server_port).begin());
 
    // Step 3. 创建Socket
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock = boost::shared_ptr<boost::asio::ip::tcp::socket>(
        new boost::asio::ip::tcp::socket(stMainService)
    );
 
    // Step 4. 连接服务器
    ptrCurSock->connect(stEndpoint);
    logger << "---- Client Thread " << boost::this_thread::get_id() << " Connect Success => " << ptrCurSock->local_endpoint().port() << std::endl;
    
    while(shall_run) {
        bool shall_sleep = false;
        char type;
        std::vector<byte> message;
        wtq_mtx.lock();
        if(waiting_queue.size()) {
            type = waiting_queue.front().type;
            message = waiting_queue.front().toMessage();
            waiting_queue.pop();
            wtq_mtx.unlock();
        } else {
            wtq_mtx.unlock();
            type = 'G';
            message = {'G'}; // get message
        }
    
        // Step 5 客户端同步发送数据
        size_t ullBufSize = message.size();
        byte buf_size_buf[] = {
            static_cast<byte>(ullBufSize >> 56),
            static_cast<byte>(ullBufSize >> 48),
            static_cast<byte>(ullBufSize >> 40),
            static_cast<byte>(ullBufSize >> 32),
            static_cast<byte>(ullBufSize >> 24),
            static_cast<byte>(ullBufSize >> 16),
            static_cast<byte>(ullBufSize >> 8),
            static_cast<byte>(ullBufSize)
        };
        boost::asio::write(*ptrCurSock, boost::asio::buffer(buf_size_buf, sizeof(size_t)));
        boost::asio::write(*ptrCurSock, boost::asio::buffer(message.data(), ullBufSize));
    
        logger << "**** Client Thread " << boost::this_thread::get_id() << " Sended Command " << type << " ( " << ullBufSize << "B )" << std::endl;
    
        // Step 6 客户端同步接收数据
        byte multibyte_buf[16];
        size_t buf_len;
        boost::asio::read(*ptrCurSock, boost::asio::buffer(multibyte_buf, 8));
        buf_len = static_cast<size_t>(multibyte_buf[0]) << 56 |
                  static_cast<size_t>(multibyte_buf[1]) << 48 |
                  static_cast<size_t>(multibyte_buf[2]) << 40 |
                  static_cast<size_t>(multibyte_buf[3]) << 32 |
                  static_cast<size_t>(multibyte_buf[4]) << 24 |
                  static_cast<size_t>(multibyte_buf[5]) << 16 |
                  static_cast<size_t>(multibyte_buf[6]) << 8 |
                  static_cast<size_t>(multibyte_buf[7]);
        logger << "---- Client Thread " << boost::this_thread::get_id() << " Start Recv " << buf_len << " B" << std::endl;
        if(buf_len == 0) {
            logger << "Skipping..." << std::endl;
            continue;
        }
        byte status;
        boost::asio::read(*ptrCurSock, boost::asio::buffer(&status, 1));
        if(status == 'Y') {
            logger << "---- Client Thread " << boost::this_thread::get_id() << " Recv Success Results. " << std::endl;
            if(type == 'G') {
                boost::asio::read(*ptrCurSock, boost::asio::buffer(&multibyte_buf, 2));
                short n_message;
                n_message = static_cast<short>(multibyte_buf[0]) << 8 |
                            static_cast<short>(multibyte_buf[1]);
                logger << "---- Client Thread " << boost::this_thread::get_id() << " Recv " << n_message << " New Messages. " << std::endl;
                if(!n_message) shall_sleep = true; // sleep a while if no message
                for(short i_message = 0; i_message < n_message; ++i_message) {
                    size_t len_sender, len_content;
                    boost::asio::read(*ptrCurSock, boost::asio::buffer(multibyte_buf, 8));
                    len_sender = static_cast<size_t>(multibyte_buf[0]) << 56 |
                                static_cast<size_t>(multibyte_buf[1]) << 48 |
                                static_cast<size_t>(multibyte_buf[2]) << 40 |
                                static_cast<size_t>(multibyte_buf[3]) << 32 |
                                static_cast<size_t>(multibyte_buf[4]) << 24 |
                                static_cast<size_t>(multibyte_buf[5]) << 16 |
                                static_cast<size_t>(multibyte_buf[6]) << 8 |
                                static_cast<size_t>(multibyte_buf[7]);
                    boost::asio::read(*ptrCurSock, boost::asio::buffer(multibyte_buf, 8));
                    len_content = static_cast<size_t>(multibyte_buf[0]) << 56 |
                                static_cast<size_t>(multibyte_buf[1]) << 48 |
                                static_cast<size_t>(multibyte_buf[2]) << 40 |
                                static_cast<size_t>(multibyte_buf[3]) << 32 |
                                static_cast<size_t>(multibyte_buf[4]) << 24 |
                                static_cast<size_t>(multibyte_buf[5]) << 16 |
                                static_cast<size_t>(multibyte_buf[6]) << 8 |
                                static_cast<size_t>(multibyte_buf[7]);
                    logger << "Len Sender: " << len_sender << "Len Content: " << len_content << std::endl;
                    std::string sender_bytes, content_bytes;
                    sender_bytes.resize(len_sender);
                    content_bytes.resize(len_content);
                    boost::asio::read(*ptrCurSock, boost::asio::buffer(sender_bytes.data(), len_sender));
                    boost::asio::read(*ptrCurSock, boost::asio::buffer(content_bytes.data(), len_content));
                    std::wstring sender = cvt_u8_u16(sender_bytes);
                    std::wstring content = cvt_u8_u16(content_bytes);
                    logger << "Sender: " << sender_bytes << " Content: " << content_bytes << std::endl;
                    msg_mtx.lock();
                    message_queue.push({sender, content});
                    msg_mtx.unlock();
                }
            }
        } else {
            logger << int(status) << "WTF???" << std::endl;
        }
        if(shall_sleep) boost::this_thread::sleep_for(boost::chrono::milliseconds(100));
    }
 
    // Step 7. 等待服务关闭
    stMainService.run();
 
    // Step 8. Socket 关闭退出
    ptrCurSock->close();

    logger << "xxxx Sock Closed." << std::endl;
}

#ifdef __WIN32
#include <windows.h>
HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
HWND hWnd = GetConsoleWindow();
boost::process::v1::wipstream is;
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

void message_show() {
    while(shall_run) {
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

void init() {
    if(!std::filesystem::exists(settings_route)) {
        fclose(fopen(settings_route,"w"));
    }
    FILE* settings_file = fopen(settings_route, "r");
    char buf[1028];
    while(size_t read = fread(buf, 1, 1024, settings_file)) settings.append(buf, buf + read);
    fclose(settings_file);
    size_t pos = 0;
    try{
        settings_json = json::dict(settings, std::move(pos));
    } catch (const std::runtime_error &e) {
        logger << "Error when parsing settings.json (" << e.what() << ") at char "<< pos << ". Using {} instead. " << std::endl;
        settings_json = json::dict();
    }
}

void destroy() {
    logger << "Quiting ... " << std::endl;
    std::string serialized;
    serialized = settings_json.serialize();
    FILE* settings_file = fopen(settings_route, "w");
    fwrite(serialized.c_str(), 1, serialized.length(), settings_file);
    fclose(settings_file);
    logger << "The Program Successfully Quited. " << std::endl;
}

int main(){
    init();
    // boost::thread ct(client_thread);
    // boost::thread wot(window_opener);
    // message_show();
    // wot.join();
    // ct.join();
    destroy();
    return 0;
}