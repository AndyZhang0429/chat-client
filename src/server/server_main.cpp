#include "serverfwd.hpp"

#include <iostream>
#include <boost/asio.hpp>
#include <boost/thread.hpp>

void server_thread(boost::asio::io_context& stMainService) {
    std::cout << "==== Server Thread "<< boost::this_thread::get_id() << " Started" << std::endl;
    stMainService.run(); // 这样，就加到线程池中去了
}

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
    for(int i = 0; i < server_num; ++i) {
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
    for(size_t i = 0; i < stls.size(); ++ i) {
        stls[i]->join();
        delete stls[i];
    }
}