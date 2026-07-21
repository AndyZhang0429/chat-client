#include "serverfwd.hpp"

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
 
int main(int argc, char* argv[]) {
    init();
    print_asio_info();
    boost::thread st(server_main_thread, 16);
    st.join();
    std::cout<< "All done, max clients: "<< g_iMaxClientNumber.load()<< std::endl;
    print_asio_info();
    destroy();
    return 0;
}