cmake_minimum_required (VERSION 2.8.12)

project (ms_play)


include_directories ("/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/include")

link_directories("/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib")

add_executable(ms_play 
  main.cpp)

target_link_libraries (ms_play -lmediastreamer -lortp -lbctoolbox -ldl -lpthread -lm)