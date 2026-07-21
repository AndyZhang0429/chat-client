#include "serverfwd.hpp"

#include <shared_mutex>
#include <map>
#include <mutex>
#include <random>
#include <boost/asio.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/atomic.hpp>

// socket
const unsigned short port = 9826;
std::map<boost::asio::ip::tcp::socket::native_handle_type, 
    std::pair<
        boost::shared_ptr<boost::asio::ip::tcp::socket>, 
        boost::shared_ptr<boost::asio::streambuf>
    >
> g_stServerSockMap;

// rand
std::random_device rd;
std::mutex mt_mtx;
std::mt19937_64 mt(rd());

// data
boost::atomic_int32_t g_iMaxClientNumber, g_iCurClientNumber;

// chat & messages
std::vector<message> message_list;
std::shared_mutex message_list_mtx;
std::map<sock_native_handle_type, std::vector<byte>> senders;
std::shared_mutex senders_mtx;
std::map<sock_native_handle_type, size_t> positions;
std::shared_mutex positions_mtx;
const byte anonymous_name[] = "Anonymous";

// account system
std::map<std::vector<byte>, std::vector<byte>> user_key_registry;
const char user_key_registry_path[] = "data/user_registry.json";
std::map<sock_native_handle_type, std::vector<byte>> user_registry;