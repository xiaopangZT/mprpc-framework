# mprpc

一个基于 C++ 的轻量级 RPC 框架：用 **muduo** 做网络通信，**Protobuf** 做序列化和服务描述，**ZooKeeper** 做服务注册与发现，并带有一个异步日志模块。

调用方通过 Protobuf 生成的 `Stub` 像调用本地函数一样发起远程调用，服务方只需继承生成的 `Service` 类实现业务逻辑，再交给框架发布即可。

## 特性

- **服务发布**：`RpcProvider::NotifyService()` 注册服务对象，框架自动收集服务名和方法名。
- **服务发现**：服务启动时把 `ip:port` 注册到 ZooKeeper 的临时节点，调用方从 ZooKeeper 查询地址，服务下线后节点自动消失。
- **网络模型**：服务端基于 muduo 的 Reactor 模型，多线程处理连接。
- **序列化**：请求参数、响应和 RPC 头部都用 Protobuf。
- **异步日志**：业务线程只把日志放进阻塞队列，后台线程负责写文件，按日期分文件。
- **错误传递**：调用失败时通过 `MprpcController` 返回错误信息。

## 整体流程

```
 caller                                   ZooKeeper                    provider
   │                                          │                           │
   │                                          │  <── 注册 /服务名/方法名 ── │  (临时节点，值为 ip:port)
   │                                          │                           │
   │  stub.Login(...)                         │                           │
   │  └─ MprpcChannel::CallMethod             │                           │
   │      ├─ 序列化请求参数 + RPC 头部          │                           │
   │      ├─ 查询 /服务名/方法名 ────────────>  │                           │
   │      │ <────────────────────── ip:port ── │                           │
   │      ├─ TCP 连接并发送请求 ───────────────────────────────────────────> │
   │      │                                                               ├─ 解析头部，找到服务和方法
   │      │                                                               ├─ 执行业务代码
   │      └─ 接收并反序列化响应 <────────────────────────────────────────── ┘
```

## 通信协议

请求报文由三部分按顺序拼接：

```
| header_size (4 字节) | RpcHeader (Protobuf) | args (Protobuf) |
```

`RpcHeader` 定义在 `src/rpcheader.proto`：

```protobuf
message RpcHeader {
    bytes service_name = 1;
    bytes method_name = 2;
    uint32 args_size = 3;
}
```

- `header_size` 是 `RpcHeader` 序列化后的字节数，用来切分前两部分，**目前按本机字节序直接存放**。
- `args_size` 记录参数的字节数，用来取出第三部分。
- 响应是序列化后的 `response` 消息，服务端发送后主动断开连接（短连接）。

## 目录结构

```
mprpc
├── CMakeLists.txt          顶层构建配置
├── autobuild.sh            一键构建脚本
├── src                     框架源码
│   ├── include             框架头文件（构建后会复制到 lib/include）
│   ├── mprpc_application.cc    框架初始化，解析命令行参数 -i
│   ├── mprpc_config.cc         配置文件解析（key=value）
│   ├── mprpc_channel.cc        调用方：序列化、服务发现、发送与接收
│   ├── mprpc_controller.cc     RPC 调用的错误状态
│   ├── rpc_provider.cc         服务方：发布服务、网络收发、分发调用
│   ├── zookeeperutil.cc        ZooKeeper 客户端封装
│   ├── logger.cc               异步日志
│   └── rpcheader.proto         RPC 头部定义
├── example
│   ├── user.proto          示例服务的接口定义
│   ├── callee              服务方示例（provider）
│   └── caller              调用方示例（caller）
├── test                    Protobuf 学习用的小测试
├── bin                     可执行文件（构建产物）
└── lib                     静态库和头文件（构建产物）
```

## 依赖

| 依赖 | 说明 |
| --- | --- |
| g++ | 需要支持 C++17 |
| CMake | 3.10 及以上 |
| Protobuf | 开发环境为 3.21（`protoc` 和 `libprotobuf-dev`） |
| muduo | 需自行编译安装，默认路径见下方 |
| ZooKeeper 服务端 | 需要 Java 运行环境 |
| ZooKeeper C 客户端 | 需要**多线程版本**：`libzookeeper_mt`，如 Ubuntu 的 `libzookeeper-mt-dev` |
| Ninja（可选） | 安装后 `autobuild.sh` 会优先使用 |

> ZooKeeper 的同步接口（`zoo_create`、`zoo_exists`、`zoo_get`）只有在定义了 `THREADED` 宏后才会声明。项目的 `src/CMakeLists.txt` 已经对 `mprpc` 库加了 `THREADED` 并链接 `zookeeper_mt`，使用者不需要再额外设置。

## 构建

```bash
./autobuild.sh          # Debug 构建
./autobuild.sh -r       # Release 构建
./autobuild.sh -c       # 清空 build 目录后重新构建
```

muduo 默认路径是 `/home/xiaopangxianren/Tools/muduo_x64`，装在别处时用环境变量指定：

```bash
MUDUO_ROOT=/path/to/muduo ./autobuild.sh
```

构建产物：

- `bin/provider`、`bin/caller`：示例程序
- `lib/libmprpc.a`：框架静态库
- `lib/include`：框架头文件，使用框架的项目只需包含这个目录

构建还会生成 `build/compile_commands.json`，供 clangd 使用。

## 配置文件

配置文件格式是 `key=value`。注释必须**单独占一行**并以 `#` 开头，不支持行尾注释。

```ini
# rpc 服务节点的 ip 和端口（provider 监听的地址，并会注册到 zookeeper）
rpcserverip=127.0.0.1
rpcserverport=50001

# zookeeper 的 ip 和端口
zookeeperip=127.0.0.1
zookeeperport=2181
```

| 配置项 | 使用者 | 说明 |
| --- | --- | --- |
| `rpcserverip` | provider | 服务监听的 IP，同时是注册到 ZooKeeper 的地址 |
| `rpcserverport` | provider | 服务监听的端口 |
| `zookeeperip` | provider、caller | ZooKeeper 地址 |
| `zookeeperport` | provider、caller | ZooKeeper 客户端端口 |

`bin/` 目录被 `.gitignore` 忽略，克隆仓库后需要自己创建 `bin/test.conf`，内容如上。

## 运行示例

**1. 启动 ZooKeeper**

```bash
cd <zookeeper 安装目录>
./bin/zkServer.sh start
./bin/zkServer.sh status        # 应显示 Mode: standalone
```

如果启动失败并提示 `Failed to bind to /0.0.0.0:8080`，说明 8080 端口被占用（ZooKeeper 的 AdminServer 默认用它）。可以临时关掉它：

```bash
SERVER_JVMFLAGS="-Dzookeeper.admin.enableServer=false" ./bin/zkServer.sh start
```

或在 `conf/zoo.cfg` 里加一行 `admin.enableServer=false`。

**2. 启动服务方**

```bash
cd bin
./provider -i test.conf
```

**3. 另开一个终端，启动调用方**

```bash
cd bin
./caller -i test.conf
```

调用成功时 caller 会输出 `rpc login response success: 1`，provider 会输出 `doing local service: Login`。

## 如何使用框架

### 1. 定义服务接口

示例见 `example/user.proto`。需要打开 `cc_generic_services` 才会生成 `Service` 和 `Stub` 类：

```protobuf
syntax = "proto3";
package fixbug;
option cc_generic_services = true;

message LoginRequest  { bytes name = 1; bytes pwd = 2; }
message LoginResponse { ResultCode result = 1; bool success = 3; }

service UserServiceRpc {
  rpc Login(LoginRequest) returns (LoginResponse);
}
```

用 `protoc user.proto --cpp_out=.` 生成 `user.pb.h` 和 `user.pb.cc`。

### 2. 发布服务（服务方）

继承生成的 `UserServiceRpc`，重写 `Login`，处理完后**必须调用 `done->Run()`**，框架靠它把响应发回去：

```cpp
class UserService : public fixbug::UserServiceRpc {
public:
    void Login(::google::protobuf::RpcController* controller, const fixbug::LoginRequest* request,
               fixbug::LoginResponse* response, ::google::protobuf::Closure* done) override {
        // 取出参数、执行本地业务、填充 response
        response->set_success(true);
        done->Run();
    }
};

int main(int argc, char** argv) {
    MprpcApplication::GetInstance().Init(argc, argv);   // 解析 -i 配置文件

    RpcProvider provider;
    provider.NotifyService(new UserService());
    provider.Run();                                      // 注册到 ZooKeeper 并开始监听
}
```

### 3. 调用服务（调用方）

```cpp
int main(int argc, char** argv) {
    MprpcApplication::GetInstance().Init(argc, argv);

    MprpcChannel channel;
    fixbug::UserServiceRpc_Stub stub(&channel);

    fixbug::LoginRequest request;
    request.set_name("zhang san");
    request.set_pwd("123456");

    fixbug::LoginResponse response;
    MprpcController controller;

    stub.Login(&controller, &request, &response, nullptr);   // 同步调用，done 传 nullptr

    if (controller.Failed()) {
        std::cout << "rpc call failed: " << controller.ErrorText() << std::endl;
        return 1;
    }
    // 使用 response ...
}
```

## ZooKeeper 节点

provider 启动时在 ZooKeeper 上创建：

```
/UserServiceRpc                永久节点，服务名
└── /Login                     临时节点，方法名，数据为 "127.0.0.1:50001"
```

方法节点是临时节点，provider 退出或崩溃后会话断开，节点自动删除，调用方就不会再拿到失效地址。

用客户端查看：

```bash
./bin/zkCli.sh -server 127.0.0.1:2181
ls /UserServiceRpc
get /UserServiceRpc/Login
```

## 日志

框架内部（`src/` 下的代码）使用 `LOG_INFO` 和 `LOG_ERR` 记录日志：

```cpp
#include "logger.h"

LOG_INFO("new connect: %s", addr.c_str());
LOG_ERR("znode create error... path:%s", path);
```

- 日志是异步的，调用方只把消息放进队列，后台线程写文件。
- 日志文件写在**进程的当前工作目录**，文件名为 `YYYY-MM-DD.txt`，一天一个文件。
- 格式：`11:25:12 => [info] 消息内容`。
- 单条消息最长 1024 字节，超出会被截断。
- 进程正常退出时，队列里剩余的日志会先写完再退出。
- 示例程序（`example/`）的输出直接打印到控制台，不走日志。

ZooKeeper C 客户端自带的日志被设置为只输出 WARN 及以上（见 `ZkClient::Start()`）。

## 已知限制

- 响应只 `recv` 一次，缓冲区 1024 字节，没有处理 TCP 半包和粘包，响应较大时会出错。
- 服务方每次响应后主动断开连接，是短连接模型，没有连接复用。
- 调用方每次调用都会新建 ZooKeeper 连接并查询，没有缓存服务地址。
- `GetData` 的缓冲区只有 64 字节，节点数据超过 63 字节会被截断。
- 只支持同步调用，`done` 参数传 `nullptr`。
- `header_size` 按本机字节序存放，跨不同字节序的机器通信需要先统一。
- 查询 ZooKeeper 失败的几个分支里没有关闭已创建的 socket，会泄漏文件描述符。
