cmake_minimum_required(VERSION 3.10)
project(mprpc)

set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

# muduo 安装路径，可用 -DMUDUO_ROOT=... 覆盖
set(MUDUO_ROOT "/home/xiaopangxianren/Tools/muduo_x64" \
  CACHE PATH "muduo install prefix")

include_directories(${MUDUO_ROOT}/include)
include_directories(${PROJECT_SOURCE_DIR}/src/include)
include_directories(${PROJECT_SOURCE_DIR}/example)

link_directories(${PROJECT_SOURCE_DIR}/lib)
link_directories(${MUDUO_ROOT}/lib)

add_subdirectory(src)
add_subdirectory(example)
