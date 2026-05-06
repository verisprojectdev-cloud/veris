cmake_minimum_required(VERSION 3.16)
project(Veris VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)

add_executable(veris
    src/main.cpp
    src/crypto/hash.cpp
    src/core/block.cpp
    src/core/miner.cpp
    src/core/blockchain.cpp
    src/core/transaction.cpp
    src/core/utxo.cpp
)

target_link_libraries(veris OpenSSL::Crypto)
target_include_directories(veris PRIVATE src)