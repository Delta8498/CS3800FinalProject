cmake_minimum_required(VERSION 4.1)
project(udplat)

set(CMAKE_CXX_STANDARD 20)

option(WITH_URING "Enable io_uring support" OFF)

add_executable(
    udplat
    config.h
    config.cpp
	results.h
	results.cpp
	udpsock.h
	udpsock.cpp
	send.h
	send.cpp
	receive.h
	receive.cpp
	epoll.h
	epoll.cpp
	poll.h
	poll.cpp
	uring.h
	uring.cpp
    main.cpp
)

if(WITH_URING)
    message(STATUS "Building with io_uring support")
    target_link_libraries(udplat PRIVATE uring)
    target_compile_definitions(udplat PRIVATE WITH_URING)
endif()
