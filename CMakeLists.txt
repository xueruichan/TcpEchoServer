cmake_minimum_required(VERSION 3.10)
project(TcpEchoServer VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
#设置可执行文件的保存路径，${CMAKE_SOURCE_DIR}/bin：当前cmake路径下的bin文件夹
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

include_directories(${CMAKE_SOURCE_DIR}/include)

file(GLOB SRC_FILES "src/*.cpp")

add_executable(TcpServer_test main.cpp ${SRC_FILES})

target_compile_options(TcpServer_test PRIVATE -Wall)

find_package(Threads REQUIRED)

target_link_libraries(TcpServer_test PRIVATE Threads::Threads)