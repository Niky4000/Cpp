#cmake_minimum_required(VERSION 4.2)
#project(HelloDll)
#
#set(CMAKE_CXX_STANDARD 23)
#
#set(CMAKE_CXX_STANDARD_REQUIRED ON)
#
#add_subdirectory(minhook)
#
## убираем MinGW runtime зависимости
#set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
#set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static")
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static-libgcc -static-libstdc++")
#set(CMAKE_BUILD_TYPE Debug)
#
#add_library(HelloDll SHARED library.cpp)
#target_link_libraries(HelloDll PRIVATE minhook)


#cmake_minimum_required(VERSION 4.2)
#project(HelloDll)
#set(CMAKE_CXX_STANDARD 23)
#add_subdirectory(minhook)
#add_library(libHelloDll SHARED library.cpp)
#target_link_libraries(libHelloDll PRIVATE minhook)



#cmake_minimum_required(VERSION 4.2)
#project(HelloDll)
#set(CMAKE_CXX_STANDARD 23)
#set(CMAKE_CXX_STANDARD_REQUIRED ON)
#add_subdirectory(minhook)
#set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
#set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static")
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static-libgcc -static-libstdc++")
#set(CMAKE_BUILD_TYPE Debug)
#add_library(libHelloDll SHARED library.cpp)
#target_link_libraries(libHelloDll PRIVATE minhook)


cmake_minimum_required(VERSION 4.2)
project(HelloDll)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_subdirectory(minhook)
# Статический runtime MSVC (/MT)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
add_library(libHelloDll SHARED library.cpp)
target_link_libraries(libHelloDll PRIVATE minhook)