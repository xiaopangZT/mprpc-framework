# 新增 .cc 文件时在这里手动添加
set(SRC_LIST
  mprpc_application.cc
  mprpc_channel.cc
  logger.cc
  mprpc_config.cc
  mprpc_controller.cc
  rpc_provider.cc
  rpcheader.pb.cc
  zookeeperutil.cc
)

# muduo 静态库未使用 -fPIC 编译，无法链接进动态库，因此 mprpc 也编译为静态库
add_library(mprpc STATIC ${SRC_LIST})

# muduo_net 依赖 muduo_base，顺序不能颠倒
# zookeeper 的同步 API(zoo_create/zoo_exists/zoo_get)只有定义 THREADED 宏才会被声明，
# 且需要链接多线程版本的 zookeeper_mt
target_compile_definitions(mprpc PUBLIC THREADED)
target_link_libraries(mprpc PUBLIC muduo_net muduo_base zookeeper_mt pthread)
