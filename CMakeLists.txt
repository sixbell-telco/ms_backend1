CMAKE_MINIMUM_REQUIRED( VERSION 2.8 )
CMAKE_POLICY( SET CMP0003 NEW )
PROJECT( hmpsx-msbackend )


SET( OPTIMIZER_LEVEL "1" )

INCLUDE ( Sixbell )

BUILD_REQUIRE( protobuf )
#BUILD_REQUIRE( ffmpeg OPTIONAL )
#BUILD_REQUIRE( mediastreamer )
#BUILD_REQUIRE( boost169 )

INCLUDE_DIRECTORIES(/home/danyba/SIXBELL/linphone-desktop/build/linphone-sdk/desktop/include)

SET( CMAKE_EXPORT_COMPILE_COMMANDS "on" )
set( CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-omit-frame-pointer")

ADD_DEFINITIONS( -DBOOST_LOG_DYN_LINK )

##########################
## Protobuf Compilation ##
##########################

FIND_PROGRAM( PROTOC protoc )
IF( "${PROTOC}" STREQUAL "PROTOC-NOTFOUND" )
  MESSAGE( FATAL_ERROR "Could NOT find Protobuf Compiler" )
ENDIF()

ADD_CUSTOM_COMMAND(
  OUTPUT
    hmp_backend.pb.cc
    hmp_backend.pb.h
  COMMAND protoc -I. --cpp_out=. hmp_backend.proto
  DEPENDS hmp_backend.proto
)

#####################################
## HMPSX Backend Server Executable ##
#####################################
LINK_DIRECTORIES(/home/danyba/SIXBELL/linphone-desktop/build/OUTPUT/lib)

SIXADD_EXE( hmpsx_msbackend_server
  src/main.cpp
  src/MediaProxy.cpp
  src/media_functions.cpp
  src/callbacks.cpp
  src/Sessions.cpp
  hmp_backend.pb.cc
)

TARGET_LINK_LIBRARIES( hmpsx_msbackend_server 
  mediastreamer
  ortp
  boost_log
  boost_log_setup
  boost_system
  boost_thread
  boost_program_options
  protobuf
  pthread
)
