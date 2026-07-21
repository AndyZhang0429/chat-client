#include "clientfwd.hpp"

#include <fstream>
#include <boost/asio.hpp>
#include <boost/atomic.hpp>
#include <boost/thread.hpp>
#include "../utils/type_definitions.hpp"
#include "../utils/utf_cvt.hpp"

void connector() {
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
    
    byte multibyte_buf[16];

    // declare type : C / chat
    char clt = 'C'; // client type
    boost::asio::write(*ptrCurSock, boost::asio::buffer(&clt, 1));
    byte empty_buf[8]; // no extra info
    boost::asio::write(*ptrCurSock, boost::asio::buffer(empty_buf, 8));
    boost::asio::read(*ptrCurSock, boost::asio::buffer(multibyte_buf, 8));
    size_t tmp = static_cast<size_t>(multibyte_buf[0]) << 56 |
                 static_cast<size_t>(multibyte_buf[1]) << 48 |
                 static_cast<size_t>(multibyte_buf[2]) << 40 |
                 static_cast<size_t>(multibyte_buf[3]) << 32 |
                 static_cast<size_t>(multibyte_buf[4]) << 24 |
                 static_cast<size_t>(multibyte_buf[5]) << 16 |
                 static_cast<size_t>(multibyte_buf[6]) << 8 |
                 static_cast<size_t>(multibyte_buf[7]);
    id.store(tmp);
    ready.store(true);

    while(shall_run.load()) {
        bool shall_sleep = false;
        char type;
        qword id;
        std::vector<byte> message;
        wtq_mtx.lock();
        req_mtx.lock();
        if(waiting_queue.size()) {
            req_mtx.unlock();
            type = waiting_queue.front().type;
            message = waiting_queue.front().toMessage();
            waiting_queue.pop();
            wtq_mtx.unlock();
        } else if(request_queue.size()) {
            wtq_mtx.unlock();
            type = request_queue.front().type;
            message.push_back(type);
            message.insert(message.end(), request_queue.front().info.begin(), request_queue.front().info.end());
            id = request_queue.front().id;
            request_queue.pop();
            req_mtx.unlock();
        } else {
            wtq_mtx.unlock();
            req_mtx.unlock();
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
        boost::asio::write(*ptrCurSock, boost::asio::buffer(buf_size_buf, 8));
        boost::asio::write(*ptrCurSock, boost::asio::buffer(message.data(), ullBufSize));
    
        logger << "**** Client Thread " << boost::this_thread::get_id() << " Sended Command " << type << " ( " << ullBufSize << "B )" << std::endl;
    
        // Step 6 客户端同步接收数据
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
        }
        if(type == 'G') {
            if(status == 'Y') {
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
        } else if (type == 'R' || type == 'L' || type == 'O') {
            rtq_mtx.lock();
            return_queue[id] = {static_cast<char>(status)};
            rtq_mtx.unlock();
        }
        if(shall_sleep) boost::this_thread::sleep_for(boost::chrono::milliseconds(100));
    }

    // Step 7. 等待服务关闭
    stMainService.run();

    // Step 8. Socket 关闭退出
    ptrCurSock->close();

    logger << "xxxx Sock Closed." << std::endl;

}