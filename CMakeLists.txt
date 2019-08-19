cmake_minimum_required (VERSION 2.8.12)

project (ms_play)


include_directories ("/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/include")
include_directories ("/usr/include/boost")

link_directories("/usr/lib64/boost")
link_directories("/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib")

add_executable(ms_play 
  main.cpp)

target_link_libraries (ms_play -lmediastreamer -lortp -lbctoolbox)
target_link_libraries (ms_play boost_program_options)
target_link_libraries (ms_play -ldl -lpthread -lm)