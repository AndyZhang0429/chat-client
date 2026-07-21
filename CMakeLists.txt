cmake_minimum_required(VERSION 3.10)

cmake_policy(SET CMP0074 NEW)

project(ChatClient VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# resources
file(COPY resources/ DESTINATION ${CMAKE_BINARY_DIR}/resources/)

# executables
add_executable(
    client 
    src/client/client.cpp
    src/client/client_vars.cpp
    src/client/client_init.cpp
    src/client/client_destroy.cpp
    src/client/client_connector.cpp
    src/client/client_message_show.cpp
    src/client/client_window_opener.cpp
)
add_executable(client_input src/popups/client_input.cpp)
add_executable(info src/popups/info.cpp)
add_executable(
    server 
    src/server/server.cpp
    src/server/server_main.cpp
    src/server/server_vars.cpp
    src/server/server_init.cpp
    src/server/server_destroy.cpp
    src/server/server_print_asio_info.cpp
    src/server/server_accept_handler.cpp
    src/server/server_signal_handler.cpp
    src/server/server_type_allocator.cpp
    src/server/server_chat_handler.cpp
)

# local libs
add_library(sha256 STATIC src/utils/sha256.cpp)
add_library(utf_cvt STATIC src/utils/utf_cvt.cpp)
add_library(json_parse STATIC src/utils/json_parse.cpp)
add_library(misc STATIC src/utils/misc.cpp)

target_link_libraries(client json_parse utf_cvt misc)
target_link_libraries(client_input utf_cvt)
target_link_libraries(info json_parse utf_cvt)
target_link_libraries(server json_parse sha256 misc)

target_link_libraries(json_parse utf_cvt)

# includes
find_package(Boost 1.89.0 REQUIRED CONFIG COMPONENTS atomic filesystem thread)
if(Boost_FOUND)
    target_include_directories(client PRIVATE ${Boost_INCLUDE_DIRS})
    target_include_directories(server PRIVATE ${Boost_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "Boost NOT Found! ")
endif()

# thrid-party libs
target_link_libraries(client ${Boost_LIBRARIES})
target_link_libraries(client_input ${Boost_LIBRARIES})
target_link_libraries(server ${Boost_LIBRARIES})

if(WIN32)
    target_link_libraries(client ws2_32)
    target_link_libraries(server ws2_32 mswsock)
else()
    message(FATAL_ERROR "The Project Can Be Only Built On Windows! ")
endif()