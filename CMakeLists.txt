cmake_minimum_required(VERSION 3.12)
project(NetworkRTCommC C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(rt_baseline_server
  src/common.c
  src/baseline_server.c
)

add_executable(rt_optimized_server
  src/common.c
  src/optimized_server.c
)

add_executable(rt_client_load
  src/common.c
  src/client_load.c
)

add_executable(udp_echo_server
  src/common.c
  src/udp_echo_server.c
)

add_executable(udp_ping
  src/common.c
  src/udp_ping.c
)

if (UNIX)
  find_package(Threads REQUIRED)
  target_link_libraries(rt_client_load PRIVATE Threads::Threads)
endif()
