#include "rpc_provider.h"

#include <functional>
#include <string>
#include <thread>

#include "mprpc_application.h"
#include "muduo/net/InetAddress.h"

void RpcProvider::NotifyService(google::protobuf::Service *service) {}

void RpcProvider::Run() {
    std::string ip = MprpcApplication::GetInstance().GetConfig().getConfigItem("rpcserverip");
    uint16_t port = atoi(MprpcApplication::GetInstance().GetConfig().getConfigItem("rpcserverport").c_str());
    muduo::net::InetAddress address(ip, port);

    muduo::net::TcpServer server(&eventLoop_, address, "rpc_server");
    server.setConnectionCallback(std::bind(&RpcProvider::OnConnection, this, std::placeholders::_1));
    server.setMessageCallback(
        std::bind(&RpcProvider::OnMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    server.setThreadNum(std::thread::hardware_concurrency());

    server.start();
    eventLoop_.loop();
}

void RpcProvider::OnConnection(const muduo::net::TcpConnectionPtr &conn) {}

void RpcProvider::OnMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp t) {}
