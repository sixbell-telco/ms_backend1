cmake_minimum_required (VERSION 2.8.12)
project (ms_play)

set(CMAKE_CXX_STANDARD "14")

# to be able to use perf for profiling 
set(CMAKE_CXX_FLAGS "-fno-omit-frame-pointer -Wall -g -ggdb -O1")

# for boost_log
add_definitions(-DBOOST_LOG_DYN_LINK) 


find_program( PROTOC protoc )
if( "${PROTOC}" STREQUAL "PROTOC-NOTFOUND" )
  message( FATAL_ERROR "Google Proto buffer compiler not found!!!!" )
endif()

add_custom_command(
  OUTPUT
    hmp_backend.pb.cc
    hmp_backend.pb.h
  COMMAND protoc -I. --cpp_out=. hmp_backend.proto
  DEPENDS hmp_backend.proto
)

include_directories ("/home/christian/Sixbell/linphone-desktop/build/linphone-sdk/desktop/include")
include_directories ("/usr/include/boost")
include_directories ("src")
include_directories (".")

link_directories("/usr/lib64/boost")
link_directories("/home/christian/Sixbell/linphone-desktop/build/linphone-sdk/desktop/lib")

add_executable(ms_play 
  src/main.cpp
  src/media_functions.cpp
  src/media_functions_bargein.cpp
  src/MediaProxy.cpp
  src/callbacks.cpp
  hmp_backend.pb.cc
  )

target_link_libraries (ms_play mediastreamer ortp bctoolbox)
target_link_libraries (ms_play boost_log boost_log_setup)
target_link_libraries (ms_play boost_program_options boost_system boost_thread)
target_link_libraries (ms_play protobuf)
target_link_libraries (ms_play dl pthread m)
