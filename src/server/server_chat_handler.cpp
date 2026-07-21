#include "serverfwd.hpp"

#include <iostream>
#include <boost/shared_ptr.hpp>
#include <boost/asio.hpp>
#include "../utils/type_definitions.hpp"
#include "../utils/sha256.hpp"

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