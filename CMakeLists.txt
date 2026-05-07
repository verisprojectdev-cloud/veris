cmake_minimum_required(VERSION 3.16)
project(veris CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)
find_package(Boost   REQUIRED COMPONENTS system)

add_executable(veris
    src/main.cpp
    src/crypto/hash.cpp
    src/core/block.cpp
    src/core/blockchain.cpp
    src/core/miner.cpp
    src/core/transaction.cpp
    src/core/utxo.cpp
    # Phase 8 — P2P
    src/network/peer.cpp
    src/network/server.cpp
    src/network/client.cpp   # NEW
    src/network/node.cpp     # NEW
)

target_include_directories(veris PRIVATE
    src
    ${Boost_INCLUDE_DIRS}
)

target_link_libraries(veris PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    Boost::system
)

# ── Windows: Winsock (required by Boost.Asio) ─────────────────────────────
if(WIN32)
    target_link_libraries(veris PRIVATE ws2_32 mswsock)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()