#ifndef __SERVERFWD_HPP
#define __SERVERFWD_HPP

#include <iostream>
#include <shared_mutex>
#include <map>
#include <mutex>
#include <random>
#include <boost/asio.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/atomic.hpp>
#include <boost/thread.hpp>
#include "../utils/type_definitions.hpp"

using sock_native_handle_type = boost::asio::basic_socket<boost::asio::ip::tcp, boost::asio::any_io_executor>::native_handle_type;

struct message {
    std::vector<byte> sender;
    std::vector<byte> content;
};

void init();
void destroy();
void print_asio_info();
void server_main_thread(int server_num);
void server_thread_accept_handler(
    boost::asio::io_context& stMainService,
    boost::asio::ip::tcp::acceptor& stAccepter,
    boost::shared_ptr<boost::asio::ip::tcp::socket>& ptrCurSock,
    const boost::system::error_code& error // Result of operation.
);
void signal_handler(
    boost::asio::io_context& ioc,
    const boost::system::error_code& error,
    int signal_number
);
inline void server_thread_send_handler(
    boost::shared_ptr<std::vector<byte>> ptrBuffStr,
    const boost::system::error_code& error, // Result of operation.
    std::size_t bytes_transferred
) {
    if (error) std::cout<< "==== Server Thread " << boost::this_thread::get_id() << " Send Failed: " << error.message() << std::endl;
}
void server_chat_handler(
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock,
    boost::shared_ptr<boost::asio::streambuf> ptrSockStreamBuff,
    bool is_head,
    const boost::system::error_code& error // Result of operation.
);
void type_allocator(
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock,
    boost::shared_ptr<boost::asio::streambuf> ptrSockStreamBuff,
    const boost::system::error_code& error // Result of operation.
);

// socket
extern const unsigned short port;
extern std::map<boost::asio::ip::tcp::socket::native_handle_type, 
    std::pair<
        boost::shared_ptr<boost::asio::ip::tcp::socket>, 
        boost::shared_ptr<boost::asio::streambuf>
    >
> g_stServerSockMap;

// rand
extern std::random_device rd;
extern std::mutex mt_mtx;
extern std::mt19937_64 mt;

// data
extern boost::atomic_int32_t g_iMaxClientNumber, g_iCurClientNumber;

// chat & messages
extern std::vector<message> message_list;
extern std::shared_mutex message_list_mtx;
extern std::map<sock_native_handle_type, std::vector<byte>> senders;
extern std::shared_mutex senders_mtx;
extern std::map<sock_native_handle_type, size_t> positions;
extern std::shared_mutex positions_mtx;
extern const byte anonymous_name[];

// account system
extern std::map<std::vector<byte>, std::vector<byte>> user_key_registry;
extern const char user_key_registry_path[];
extern std::map<sock_native_handle_type, std::vector<byte>> user_registry;

#endif