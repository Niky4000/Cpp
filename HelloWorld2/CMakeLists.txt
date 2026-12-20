#cmake_minimum_required(VERSION 4.2)
#project(HelloWorld2)
#
#set(CMAKE_CXX_STANDARD 26)
#
#add_subdirectory(minhook)
#
#add_executable(hwd main.cpp)
#add_executable(hwd WIN32 main.cpp)

#cmake_minimum_required(VERSION 4.2)
#project(HelloWorld2)
#set(CMAKE_CXX_STANDARD 23)
#set(CMAKE_CXX_STANDARD_REQUIRED ON)
#add_subdirectory(minhook)
#add_executable(hwd main.cpp)
##add_executable(hwd WIN32 main.cpp)
#target_link_libraries(hwd PRIVATE minhook)
#target_link_options(hwd PRIVATE -static -static-libgcc -static-libstdc++)

#target_compile_options(hwd PRIVATE -Wall -Wextra -Werror -Wpedantic)





cmake_minimum_required(VERSION 4.2)
project(HelloWorld2)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_subdirectory(minhook)
# Статическая линковка CRT (/MT)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
add_executable(hwd main.cpp)
target_link_libraries(hwd PRIVATE minhook)