cmake_minimum_required(VERSION 3.16)
project(phantom_messenger VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(phantom-cli client/src/main.cpp)

if(WIN32)
    target_link_libraries(phantom-cli PRIVATE ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(phantom-cli PRIVATE Threads::Threads)
endif()

if(MSVC)
    target_compile_options(phantom-cli PRIVATE /W4)
else()
    target_compile_options(phantom-cli PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS phantom-cli RUNTIME DESTINATION bin)
