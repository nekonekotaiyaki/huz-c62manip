# c62manip

cmake_minimum_required(VERSION 3.16)
project(c62manip CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MINGW)
	# DLL を一緒に置かなくてよいように、静的リンクにする
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
endif()

# 出力先
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

find_package(SDL2 REQUIRED CONFIG)
add_subdirectory(third_party)
add_subdirectory(src)

# テスト（cmake -DC62MANIP_BUILD_TESTS=ON）
option(C62MANIP_BUILD_TESTS "Build unit tests" OFF)
if(C62MANIP_BUILD_TESTS)
	enable_testing()
	add_subdirectory(test)
endif()
