#include "serverfwd.hpp" // this can also be in utils

#include <iostream>
#include <boost/asio.hpp>

void signal_handler(
    boost::asio::io_context& ioc,
    const boost::system::error_code& error,
    int signal_number
) {
    if (error) std::cout<< error.message()<< std::endl;
    std::cout<< "Catch a signal: "<< signal_number<< std::endl;
    ioc.stop();
}