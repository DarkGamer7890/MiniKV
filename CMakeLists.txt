cmake_minimum_required(VERSION 3.16)
project(MiniKV CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O2")
add_compile_options(-Wall -Wextra)

option(MINIKV_SANITIZE "build with address/undefined sanitizers" OFF)
if(MINIKV_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -g)
    add_link_options(-fsanitize=address,undefined)
endif()

include_directories(include)
find_package(Threads REQUIRED)

# shared bits used by both server and tests/benchmark
add_library(minikv_core
    src/wal.cpp
    src/mmap_store.cpp
)
target_link_libraries(minikv_core PUBLIC Threads::Threads)

add_executable(minikv_server src/main_server.cpp src/server.cpp)
target_link_libraries(minikv_server PRIVATE minikv_core)

add_executable(minikv_client src/main_client.cpp src/client.cpp)
target_link_libraries(minikv_client PRIVATE Threads::Threads)

add_executable(benchmark benchmark/benchmark.cpp)
target_link_libraries(benchmark PRIVATE minikv_core)

enable_testing()

add_executable(test_hash_table tests/test_hash_table.cpp)
target_link_libraries(test_hash_table PRIVATE Threads::Threads)
add_test(NAME test_hash_table COMMAND test_hash_table)

add_executable(test_kv_store tests/test_kv_store.cpp)
target_link_libraries(test_kv_store PRIVATE Threads::Threads)
add_test(NAME test_kv_store COMMAND test_kv_store)

add_executable(test_concurrency tests/test_concurrency.cpp)
target_link_libraries(test_concurrency PRIVATE Threads::Threads)
add_test(NAME test_concurrency COMMAND test_concurrency)
