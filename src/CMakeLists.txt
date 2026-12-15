aux_source_directory(. SRC_LIST)

# muduo 静态库未使用 -fPIC 编译，无法链接进动态库，因此 mprpc 也编译为静态库
add_library(mprpc STATIC ${SRC_LIST})

# muduo_net 依赖 muduo_base，顺序不能颠倒
target_link_libraries(mprpc PUBLIC muduo_net muduo_base pthread)
