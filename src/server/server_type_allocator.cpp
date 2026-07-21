#include "serverfwd.hpp"

#include <vector>
#include <boost/shared_ptr.hpp>
#include <boost/asio.hpp>
#include "../utils/type_definitions.hpp"

void type_allocator(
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