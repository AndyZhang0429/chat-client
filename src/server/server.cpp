#include <cstdio>
#include <iostream>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <sstream>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <random>
#include <boost/asio.hpp>
#include <boost/random.hpp>
#include <boost/bind/bind.hpp>
#include <boost/thread.hpp>
#include <boost/smart_ptr.hpp>
#include <boost/atomic.hpp>
#include "../utils/type_definitions.hpp"
#include "../utils/sha256.hpp"
#include "../utils/misc.hpp"
#include "../utils/json_parse.hpp"

constexpr unsigned short port = 9826;

std::random_device rd;
std::mutex mt_mtx;
std::mt19937_64 mt(rd());

void signal_handler(
    boost::asio::io_context& stMainService,
    const boost::system::error_code& error,
    int signal_number
) {
    if (error)
    {
        std::cout<< error.message()<< std::endl;
    }
 
    std::cout<< "Catch a signal: "<< signal_number<< std::endl;
 
    stMainService.stop();
}
 
 
/** 服务器 socket连接表 **/
std::map<boost::asio::ip::tcp::socket::native_handle_type, 
    std::pair<
        boost::shared_ptr<boost::asio::ip::tcp::socket>, 
        boost::shared_ptr<boost::asio::streambuf>
    >
> g_stServerSockMap;
 
boost::atomic_int32_t g_iMaxClientNumber, g_iCurClientNumber;
 
/**
 * 服务器异步发送数据回调函数
 * @param [in] ptrBuffStr 发送的数据buff(传过来仅是为了给智能指针计数+1，防止释放数据的)
 * @param [in] error 错误信息
 * @param [in] bytes_transferred 发送的数据大小
 */
void server_thread_send_handler(
    boost::shared_ptr<std::vector<byte>> ptrBuffStr,
    const boost::system::error_code& error, // Result of operation.
    std::size_t bytes_transferred
) {
    if (error)
    {
        std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Send Failed: "<< error.message()<< std::endl;
    }
}

struct message {
    std::vector<byte> sender;
    std::vector<byte> content;
};

using sock_native_handle_type = boost::asio::basic_socket<boost::asio::ip::tcp, boost::asio::any_io_executor>::native_handle_type;
std::vector<message> message_list;
std::shared_mutex message_list_mtx;
std::map<sock_native_handle_type, std::vector<byte>> senders;
std::shared_mutex senders_mtx;
std::map<sock_native_handle_type, size_t> positions;
std::shared_mutex positions_mtx;
const byte anonymous_name[] = "Anonymous";
std::map<std::vector<byte>, std::vector<byte>> user_key_registry;
std::map<sock_native_handle_type, std::vector<byte>> user_registry;

void server_chat_handler(
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock,
    boost::shared_ptr<boost::asio::streambuf> ptrSockStreamBuff,
    bool is_head,
    const boost::system::error_code& error // Result of operation.
);

void server_allocator(
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock,
    boost::shared_ptr<boost::asio::streambuf> ptrSockStreamBuff,
    const boost::system::error_code& error // Result of operation.
) {
    boost::asio::streambuf::const_buffers_type bufs = ptrSockStreamBuff->data();
    std::vector<byte> type_bytes(boost::asio::buffers_begin(bufs), boost::asio::buffers_begin(bufs) + 1);
    std::vector<byte> ex_bytes(boost::asio::buffers_begin(bufs) + 1, boost::asio::buffers_begin(bufs) + 9);
    size_t data_ex = static_cast<size_t>(ex_bytes[0]) << 56 |
                       static_cast<size_t>(ex_bytes[1]) << 48 |
                       static_cast<size_t>(ex_bytes[2]) << 40 |
                       static_cast<size_t>(ex_bytes[3]) << 32 |
                       static_cast<size_t>(ex_bytes[4]) << 24 |
                       static_cast<size_t>(ex_bytes[5]) << 16 |
                       static_cast<size_t>(ex_bytes[6]) << 8 |
                       static_cast<size_t>(ex_bytes[7]);
    boost::shared_ptr<std::vector<byte>> back_data = boost::make_shared<std::vector<byte>>();
    ptrSockStreamBuff->consume(9);
    switch(type_bytes[0]) {
        case 'C': {
            mt_mtx.lock();
            size_t id = mt();
            mt_mtx.unlock();
            back_data->push_back(static_cast<byte>(id >> 56));
            back_data->push_back(static_cast<byte>(id >> 48));
            back_data->push_back(static_cast<byte>(id >> 40));
            back_data->push_back(static_cast<byte>(id >> 32));
            back_data->push_back(static_cast<byte>(id >> 24));
            back_data->push_back(static_cast<byte>(id >> 16));
            back_data->push_back(static_cast<byte>(id >> 8));
            back_data->push_back(static_cast<byte>(id));
            break;
        }
        default: {
            back_data->assign(8, 0);
            break;
        }
    }            
    boost::asio::async_write(*ptrCurSock, boost::asio::buffer(back_data->data(), 8), boost::asio::transfer_exactly(8),
        boost::bind(server_thread_send_handler, back_data, boost::placeholders::_1, boost::placeholders::_2)
    );
    switch(type_bytes[0]) {
        case 'C': {
            std::cout << "---- Connect type C: chat" << std::endl;
            boost::asio::async_read(*ptrCurSock, *ptrSockStreamBuff, boost::asio::transfer_exactly(sizeof(size_t)), boost::bind(
                server_chat_handler, ptrCurSock, ptrSockStreamBuff, true, boost::placeholders::_1
            ));
            break;
        }
        default: {
            break;
        }
    }
}
void server_chat_handler(
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock,
    boost::shared_ptr<boost::asio::streambuf> ptrSockStreamBuff,
    bool is_head,
    const boost::system::error_code& error // Result of operation.
) {   
    if(ptrSockStreamBuff->size()) {
        if(is_head) {
            // 获得长度
            boost::asio::streambuf::const_buffers_type bufs = ptrSockStreamBuff->data();
            std::vector<byte> size_bytes(boost::asio::buffers_begin(bufs), boost::asio::buffers_begin(bufs) + sizeof(size_t));
            size_t recv_size = static_cast<size_t>(size_bytes[0]) << 56 |
                               static_cast<size_t>(size_bytes[1]) << 48 |
                               static_cast<size_t>(size_bytes[2]) << 40 |
                               static_cast<size_t>(size_bytes[3]) << 32 |
                               static_cast<size_t>(size_bytes[4]) << 24 |
                               static_cast<size_t>(size_bytes[5]) << 16 |
                               static_cast<size_t>(size_bytes[6]) << 8 |
                               static_cast<size_t>(size_bytes[7]);
            std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Sock "<< ptrCurSock->native_handle() << " Shall have "<< recv_size << " B of data. " << std::endl;
            ptrSockStreamBuff->consume(sizeof(size_t));
            // 重新监听
            boost::asio::async_read(*ptrCurSock, *ptrSockStreamBuff, boost::asio::transfer_exactly(recv_size), boost::bind(
                server_chat_handler, ptrCurSock, ptrSockStreamBuff, false, boost::placeholders::_1
            ));
        } else {
            // 处理数据
            boost::asio::streambuf::const_buffers_type bufs = ptrSockStreamBuff->data();
            std::vector<byte> recv_bytes(boost::asio::buffers_begin(bufs), boost::asio::buffers_end(bufs));
            std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Sock "<< ptrCurSock->native_handle() << " Recieved "<< recv_bytes.size() << " B of data. " << std::endl;
            ptrSockStreamBuff->consume(recv_bytes.size());
            
            byte type = recv_bytes[0];

            std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Sock "<< ptrCurSock->native_handle() << " Recieved Command "<< type << std::endl;
            std::vector<byte> back_data;
            switch(type) {
                case 'S':{ // message
                    senders_mtx.lock();
                    message_list_mtx.lock();
                    if(!senders.count(ptrCurSock->native_handle())) senders[ptrCurSock->native_handle()] = std::vector<byte>(anonymous_name, anonymous_name + 9);
                    message_list.push_back({senders[ptrCurSock->native_handle()], std::vector<byte>(recv_bytes.begin()+1, recv_bytes.end())});
                    senders_mtx.unlock();
                    message_list_mtx.unlock();
                    back_data.push_back('Y');
                    break;
                }
                case 'N':{ // name
                    senders_mtx.lock();
                    senders[ptrCurSock->native_handle()] = std::vector<byte>(recv_bytes.begin()+1, recv_bytes.end());
                    senders_mtx.unlock();
                    back_data.push_back('Y');
                    break;
                }
                case 'G':{ // get new messages
                    positions_mtx.lock();
                    if(!positions.count(ptrCurSock->native_handle())) {
                        positions[ptrCurSock->native_handle()] = 0;
                    }
                    size_t origin = positions[ptrCurSock->native_handle()];
                    message_list_mtx.lock_shared();
                    size_t count_messages = message_list.size() - origin;
                    if(count_messages >= 65536) count_messages = 65535;
                    positions[ptrCurSock->native_handle()] += count_messages;
                    positions_mtx.unlock();
                    back_data.push_back('Y');
                    back_data.push_back(static_cast<byte>(count_messages >> 8)); // high
                    back_data.push_back(static_cast<byte>(count_messages)); // low
                    for(size_t message_id = origin; message_id < origin + count_messages; ++message_id) {
                        size_t len_sender_id = message_list[message_id].sender.size();
                        size_t len_content = message_list[message_id].content.size();
                        back_data.push_back(static_cast<byte>(len_sender_id >> 56));
                        back_data.push_back(static_cast<byte>(len_sender_id >> 48));
                        back_data.push_back(static_cast<byte>(len_sender_id >> 40));
                        back_data.push_back(static_cast<byte>(len_sender_id >> 32));
                        back_data.push_back(static_cast<byte>(len_sender_id >> 24));
                        back_data.push_back(static_cast<byte>(len_sender_id >> 16));
                        back_data.push_back(static_cast<byte>(len_sender_id >> 8));
                        back_data.push_back(static_cast<byte>(len_sender_id));
                        back_data.push_back(static_cast<byte>(len_content >> 56));
                        back_data.push_back(static_cast<byte>(len_content >> 48));
                        back_data.push_back(static_cast<byte>(len_content >> 40));
                        back_data.push_back(static_cast<byte>(len_content >> 32));
                        back_data.push_back(static_cast<byte>(len_content >> 24));
                        back_data.push_back(static_cast<byte>(len_content >> 16));
                        back_data.push_back(static_cast<byte>(len_content >> 8));
                        back_data.push_back(static_cast<byte>(len_content));
                        std::cout << "Message" << message_id << ", Length: " << len_content << std::endl;
                        back_data.insert(back_data.end(), message_list[message_id].sender.begin(), message_list[message_id].sender.end());
                        back_data.insert(back_data.end(), message_list[message_id].content.begin(), message_list[message_id].content.end());
                    }
                    message_list_mtx.unlock_shared();
                    break;
                }
                case 'R': { // register user
                    size_t start;
                    start = 1;
                    size_t name_len = static_cast<size_t>(recv_bytes[start + 0]) << 56 |
                                      static_cast<size_t>(recv_bytes[start + 1]) << 48 |
                                      static_cast<size_t>(recv_bytes[start + 2]) << 40 |
                                      static_cast<size_t>(recv_bytes[start + 3]) << 32 |
                                      static_cast<size_t>(recv_bytes[start + 4]) << 24 |
                                      static_cast<size_t>(recv_bytes[start + 5]) << 16 |
                                      static_cast<size_t>(recv_bytes[start + 6]) << 8 |
                                      static_cast<size_t>(recv_bytes[start + 7]);
                    start += 8;
                    std::vector<byte> user_name(recv_bytes.begin() + start, recv_bytes.begin() + start + name_len);
                    start += name_len;
                    size_t password_len = static_cast<size_t>(recv_bytes[start + 0]) << 56 |
                                          static_cast<size_t>(recv_bytes[start + 1]) << 48 |
                                          static_cast<size_t>(recv_bytes[start + 2]) << 40 |
                                          static_cast<size_t>(recv_bytes[start + 3]) << 32 |
                                          static_cast<size_t>(recv_bytes[start + 4]) << 24 |
                                          static_cast<size_t>(recv_bytes[start + 5]) << 16 |
                                          static_cast<size_t>(recv_bytes[start + 6]) << 8 |
                                          static_cast<size_t>(recv_bytes[start + 7]);
                    start += 8;
                    std::vector<byte> user_pass(recv_bytes.begin() + start, recv_bytes.begin() + start + password_len);
                    start += password_len;
                    sha256::sha256 hasher;
                    hasher.reset();
                    hasher.append(user_pass);
                    std::vector<byte> hashed = hasher.calculate();
                    if(user_key_registry.count(user_name)) back_data.push_back('C'); // collided
                    else {
                        user_key_registry[user_name] = hashed;
                        back_data.push_back('Y');
                    }
                    break;
                }
                case 'L': { // login
                    size_t start;
                    start = 1;
                    size_t name_len = static_cast<size_t>(recv_bytes[start + 0]) << 56 |
                                      static_cast<size_t>(recv_bytes[start + 1]) << 48 |
                                      static_cast<size_t>(recv_bytes[start + 2]) << 40 |
                                      static_cast<size_t>(recv_bytes[start + 3]) << 32 |
                                      static_cast<size_t>(recv_bytes[start + 4]) << 24 |
                                      static_cast<size_t>(recv_bytes[start + 5]) << 16 |
                                      static_cast<size_t>(recv_bytes[start + 6]) << 8 |
                                      static_cast<size_t>(recv_bytes[start + 7]);
                    start += 8;
                    std::vector<byte> user_name(recv_bytes.begin() + start, recv_bytes.begin() + start + name_len);
                    start += name_len;
                    size_t password_len = static_cast<size_t>(recv_bytes[start + 0]) << 56 |
                                          static_cast<size_t>(recv_bytes[start + 1]) << 48 |
                                          static_cast<size_t>(recv_bytes[start + 2]) << 40 |
                                          static_cast<size_t>(recv_bytes[start + 3]) << 32 |
                                          static_cast<size_t>(recv_bytes[start + 4]) << 24 |
                                          static_cast<size_t>(recv_bytes[start + 5]) << 16 |
                                          static_cast<size_t>(recv_bytes[start + 6]) << 8 |
                                          static_cast<size_t>(recv_bytes[start + 7]);
                    start += 8;
                    std::vector<byte> user_pass(recv_bytes.begin() + start, recv_bytes.begin() + start + password_len);
                    start += password_len;
                    sha256::sha256 hasher;
                    hasher.reset();
                    hasher.append(user_pass);
                    std::vector<byte> hashed = hasher.calculate();
                    if(!user_key_registry.count(user_name)) back_data.push_back('U'); // unfound
                    else if(user_key_registry[user_name] == hashed) {
                        user_registry[ptrCurSock->native_handle()] = user_name;
                        back_data.push_back('Y');
                    } else {
                        back_data.push_back('W'); // wrong password
                    }
                    break;
                }
                case 'O': { // logout
                    if(user_registry.count(ptrCurSock->native_handle())) {
                        user_registry.erase(ptrCurSock->native_handle());
                        back_data.push_back('Y');
                    } else {
                        back_data.push_back('U');
                    }
                    break;
                }
                default: {
                    std::cout << "Unknown Request " << int(type) << std::endl;
                    break;
                }
            }

            std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Sock "<< ptrCurSock->native_handle() << " Return (" << back_data.size() << "B) Prearing Finished. " << std::endl;
    
            // 先发Buff长度
            size_t uBufLen = back_data.size();
            boost::shared_ptr<std::vector<byte>> tmp_buf = boost::make_shared<std::vector<byte>>();
            tmp_buf -> assign({
                static_cast<byte>(uBufLen >> 56), 
                static_cast<byte>(uBufLen >> 48), 
                static_cast<byte>(uBufLen >> 40), 
                static_cast<byte>(uBufLen >> 32), 
                static_cast<byte>(uBufLen >> 24), 
                static_cast<byte>(uBufLen >> 16), 
                static_cast<byte>(uBufLen >> 8), 
                static_cast<byte>(uBufLen)
            });
            boost::shared_ptr<std::vector<byte>> data_buf = boost::make_shared<std::vector<byte>>(back_data.begin(), back_data.end());
            boost::asio::async_write(*ptrCurSock, boost::asio::buffer(tmp_buf->data(), 8), boost::asio::transfer_exactly(8),
                boost::bind(server_thread_send_handler, tmp_buf, boost::placeholders::_1, boost::placeholders::_2)
            );
    
            // 再发数据
            boost::asio::async_write(*ptrCurSock, boost::asio::buffer(data_buf->data(), back_data.size()), boost::asio::transfer_exactly(back_data.size()),
                boost::bind(server_thread_send_handler, data_buf, boost::placeholders::_1, boost::placeholders::_2)
            );
    
            // 重新监听
            boost::asio::async_read(*ptrCurSock, *ptrSockStreamBuff, boost::asio::transfer_exactly(sizeof(size_t)), boost::bind(
                server_chat_handler, ptrCurSock, ptrSockStreamBuff, true, boost::placeholders::_1
            ));
        }
    }
 
    // 关闭退出
    if (error == boost::asio::error::eof)
    {
        std::cout<< "xxxx Server Thread "<< boost::this_thread::get_id()<< " Sock Release: "<< ptrCurSock->native_handle()<< std::endl;
        g_stServerSockMap.erase(ptrCurSock->native_handle());
 
        g_iCurClientNumber.fetch_sub(1);
        return;
    } else if (error) {
        std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Recv Failed: "<< error.message()<< std::endl;
        return;
    }
}
 
/**
 * 服务器异步接受Socket回调函数
 * @param [in] stMainService 服务对象
 * @param [in] stAccepter 接受Socket
 * @param [in] ptrCurSock 建立连接的Socket
 * @param [in] error 错误信息
 */
void server_thread_accept_handler(
    boost::asio::io_context& stMainService,
    boost::asio::ip::tcp::acceptor& stAccepter,
    boost::shared_ptr<boost::asio::ip::tcp::socket>& ptrCurSock,
    const boost::system::error_code& error // Result of operation.
) {
    if (error)
    {
       std::cout<< "++++ Server Accept Failed: "<< error.message()<< std::endl;
       return;
    }
 
    std::cout<< "++++ Server Thread "<< boost::this_thread::get_id()<< " Accept a socket: "<< ptrCurSock->native_handle()<< std::endl;
    std::cout<< "\tServer Thread Local End Point:"<< std::endl<<
         "\t\tServer Thread Address: "<< ptrCurSock->local_endpoint().address().to_string()<< std::endl<< 
         "\t\tServer Thread Port: "<< ptrCurSock->local_endpoint().port()<< std::endl<< 
         "\t\tServer Thread Protocol: "<< ptrCurSock->local_endpoint().protocol().protocol()<< std::endl;
    std::cout<< "\tServer Thread Remote End Point:"<< std::endl<<
        "\t\tServer Thread Address: "<< ptrCurSock->remote_endpoint().address().to_string()<< std::endl<< 
         "\t\tServer Thread Port: "<< ptrCurSock->remote_endpoint().port()<< std::endl<< 
         "\t\tServer Thread Protocol: "<< ptrCurSock->remote_endpoint().protocol().protocol()<< std::endl;
    
    g_iCurClientNumber.fetch_add(1);
    g_iMaxClientNumber = std::max(g_iMaxClientNumber.load(), g_iCurClientNumber.load());
 
    // Step 5.1 接受链入的Socket
    g_stServerSockMap[ptrCurSock->native_handle()] = std::make_pair(
        ptrCurSock, 
        boost::shared_ptr<boost::asio::streambuf>(
            new boost::asio::streambuf()
        )
    );
 
    // Step 5.2 设置Socket接收数据回调
    boost::shared_ptr<boost::asio::streambuf> ptrSockStreamBuff = g_stServerSockMap[ptrCurSock->native_handle()].second;
    boost::asio::async_read(*ptrCurSock, *ptrSockStreamBuff, boost::asio::transfer_exactly(9), boost::bind(
        server_allocator, ptrCurSock, ptrSockStreamBuff, boost::placeholders::_1
    ));
 
    // Step 5.3 创建Socket, 接受新Socket
    ptrCurSock = boost::shared_ptr<boost::asio::ip::tcp::socket>(
        new boost::asio::ip::tcp::socket(stMainService)
    );
 
    stAccepter.async_accept(*ptrCurSock, boost::bind(
        server_thread_accept_handler, boost::ref(stMainService), boost::ref(stAccepter), boost::ref(ptrCurSock), boost::placeholders::_1
    ));
}
 
/**
 * 服务器工作线程
 * @param [in] stMainService 服务对象
 */
void server_thread(boost::asio::io_context& stMainService) {
    std::cout<< "==== Server Thread "<< boost::this_thread::get_id()<< " Started"<< std::endl;
    stMainService.run(); // 这样，就加到线程池中去了
}
 
/**
 * 服务器主线程
 * @param [in] server_num 服务线程数
 */
void server_main_thread(int server_num) {
    // Step 1. 创建服务对象
    static boost::asio::io_context stMainService;
 
    // Step 2. 创建地址生成器及生成地址
    boost::asio::ip::tcp::resolver stResolver(stMainService);
    boost::asio::ip::tcp::endpoint stEndpoint(boost::asio::ip::tcp::v4(), port);
 
    // Step 3. 创建接收器
    boost::asio::ip::tcp::acceptor stAccepter(stMainService, stEndpoint);
 
    // Step 4. 创建Socket
    boost::shared_ptr<boost::asio::ip::tcp::socket> ptrCurSock = boost::shared_ptr<boost::asio::ip::tcp::socket>(
        new boost::asio::ip::tcp::socket(stMainService)
    );
 
    stAccepter.async_accept(*ptrCurSock, boost::bind(
        server_thread_accept_handler, boost::ref(stMainService), boost::ref(stAccepter), boost::ref(ptrCurSock), boost::placeholders::_1
    ));
 
    // Step 5. 创建线程并加入到服务线程池
    std::vector<boost::thread*> stls;
    for (int i = 0; i < server_num; ++ i)
    {
        // 打印输出错开
        boost::this_thread::sleep_for(boost::chrono::milliseconds(1));
        stls.push_back(
            new boost::thread(server_thread, boost::ref(stMainService))
        );
    }
 
    // Ctrl + C退出服务
    boost::asio::signal_set stSigs(stMainService);
    stSigs.add(SIGINT);
    stSigs.add(SIGTERM);
    stSigs.async_wait(boost::bind(signal_handler, boost::ref(stMainService), boost::placeholders::_1, boost::placeholders::_2));
 
    // Step 6. 阻塞主线程，等待服务线程退出
    for (size_t i = 0; i < stls.size(); ++ i)
    {
        stls[i]->join();
        delete stls[i];
    }
}

void print_asio_info();

const char user_key_registry_path[] = "data/user_registry.json";

void init() {
    std::string reg_string = read_file(user_key_registry_path);
    json::dict reg_dict;
    try{
        reg_dict = json::dict(reg_string);
    } catch (const std::exception &e) {
        // do nothing (?
    }
    for(std::pair<json::string, json::basic_object*> key_pair : reg_dict.getItems())
        if(key_pair.second->is_string()) 
            user_key_registry[sha256::string_to_bytes(key_pair.first.getObject())] = sha256::from_hex(reinterpret_cast<json::string*>(key_pair.second)->getObject());
}
 
void destroy() {
    std::cout << "Quiting..." << std::endl;
    json::dict reg_dict;
    std::map<json::string, json::basic_object*> tmp;
    for(std::pair<std::vector<byte>, std::vector<byte>> key_pair : user_key_registry) 
        tmp[json::string().setObject(sha256::bytes_to_string(key_pair.first))] = &(new json::string())->setObject(sha256::hex_of(key_pair.second));
    reg_dict.setItems(tmp);
    write_file(user_key_registry_path, reg_dict.serialize());
    std::cout << "Quited!" << std::endl;
}
 
int main(int argc, char* argv[]) {
    init();

    print_asio_info();
 
    g_iMaxClientNumber.store(0);
    g_iCurClientNumber.store(0);
 
    boost::thread st(server_main_thread, 16);
    
    st.join();
 
    std::cout<< "All done, max clients: "<< g_iMaxClientNumber.load()<< std::endl;
 
    print_asio_info();

    destroy();
 
    return 0;
}
 
void print_asio_info()
{
    #if defined(BOOST_ASIO_HAS_IOCP)
        std::cout<< "Boost.Asio using iocp"<< std::endl;
 
        #if defined(BOOST_ASIO_HAS_SERIAL_PORT)
            std::cout<< "\tSerial Port: enabled"<< std::endl;
        #else
            std::cout<< "\tSerial Port: disabled"<< std::endl;
        #endif
 
        #if defined(BOOST_ASIO_HAS_WINDOWS_STREAM_HANDLE)
            std::cout<< "\tStream handle: enabled"<< std::endl;
        #else
            std::cout<< "\tStream handle: disabled"<< std::endl;
        #endif
 
        #if defined(BOOST_ASIO_HAS_WINDOWS_RANDOM_ACCESS_HANDLE)
            std::cout<< "\tWindows Random Access Handle: enabled"<< std::endl;
        #else
            std::cout<< "\tWindows Random Access Handle: disabled"<< std::endl;
        #endif
 
        #if defined(BOOST_ASIO_HAS_WINDOWS_OBJECT_HANDLE)
            std::cout<< "\tObject Handle: enabled"<< std::endl;
        #else
            std::cout<< "\tObject Handle: disabled"<< std::endl;
        #endif
 
        #if defined(BOOST_ASIO_HAS_WINDOWS_OVERLAPPED_PTR)
            std::cout<< "\tWindows Overlapped Ptr: enabled"<< std::endl;
        #else
            std::cout<< "\tWindows Overlapped Ptr: disabled"<< std::endl;
        #endif
    #elif defined(BOOST_ASIO_HAS_EPOLL)
        std::cout<< "Boost.Asio using epoll."<< std::endl;
        #if defined(BOOST_ASIO_HAS_EVENTFD)
            std::cout<< "\teventfd: enabled"<< std::endl;
        #else
            std::cout<< "\teventfd: disabled"<< std::endl;
        #endif
        #if defined(BOOST_ASIO_HAS_TIMERFD)
            std::cout<< "\timerfd: enabled"<< std::endl;
        #else
            std::cout<< "\timerfd: disabled"<< std::endl;
        #endif
    #elif defined(BOOST_ASIO_HAS_KQUEUE)
        std::cout<< "Boost.Asio using kqueue"<< std::endl;
    #elif defined(BOOST_ASIO_HAS_DEV_POLL)
        std::cout<< "Boost.Asio using solaris: /dev/poll"<< std::endl;
    #endif
 
    #if defined(BOOST_ASIO_HAS_POSIX_STREAM_DESCRIPTOR)
        std::cout<< "Posix Stream Descriptor: enabled"<< std::endl;
    #else
        std::cout<< "Posix Stream Descriptor: disabled"<< std::endl;
    #endif
 
    #if defined(BOOST_ASIO_HAS_LOCAL_SOCKETS)
        std::cout<< "Unix domain socket: enabled"<< std::endl;
    #else
        std::cout<< "Unix domain socket: disabled"<< std::endl;
    #endif
 
    #if defined(BOOST_ASIO_HAS_SIGACTION)
        std::cout<< "sigaction: enabled"<< std::endl;
    #else
        std::cout<< "sigaction: disabled"<< std::endl;
    #endif
}