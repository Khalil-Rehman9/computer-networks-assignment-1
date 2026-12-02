cmake_minimum_required(VERSION 3.16)
project(netlab CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

set(PROGRAMS
  daytime_server daytime_client
  echo_server echo_client
  web_server
  frame_server frame_client
  thread_server select_server
  chat_server chat_client)

foreach(prog ${PROGRAMS})
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${prog}.cpp)
    add_executable(${prog} ${prog}.cpp)
    target_link_libraries(${prog} PRIVATE Threads::Threads)
    if(WIN32)
      target_link_libraries(${prog} PRIVATE ws2_32)
    endif()
  endif()
endforeach()
