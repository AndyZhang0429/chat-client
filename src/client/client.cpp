#include "clientfwd.hpp"

#include <boost/thread.hpp>

int main(){
    init();
    boost::thread ct(connector);
    boost::thread wot(window_opener);
    message_show();
    wot.join();
    ct.join();
    destroy();
    return 0;
}