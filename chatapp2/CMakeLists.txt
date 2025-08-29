cmake_minimum_required(VERSION 3.10)
project(ChatApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Legacy FindBoost
set(Boost_USE_STATIC_LIBS ON)
set(Boost_USE_MULTITHREADED ON)
set(Boost_USE_STATIC_RUNTIME OFF)
set(BOOST_ROOT "/opt/homebrew/opt/boost")
set(Boost_INCLUDE_DIR "/opt/homebrew/opt/boost/include")
set(Boost_LIBRARY_DIR "/opt/homebrew/opt/boost/lib")

find_package(Boost 1.89 REQUIRED COMPONENTS system)

include_directories(
    ${Boost_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/networkLibrary
    ${CMAKE_SOURCE_DIR}/utils
)

add_library(networkLibrary STATIC networkLibrary/networkLibrary.cpp networkLibrary/networkLibrary.h)
add_library(utils STATIC utils/Logger.cpp utils/Logger.h)

add_executable(chat_server chatServer/async_server.cpp)
target_link_libraries(chat_server networkLibrary utils ${Boost_LIBRARIES} pthread)

add_executable(chat_client chatClient/async_client.cpp)
target_link_libraries(chat_client networkLibrary utils ${Boost_LIBRARIES} pthread)
