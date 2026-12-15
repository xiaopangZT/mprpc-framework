#pragma once

#include <google/protobuf/service.h>
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <memory>

class RpcProvider {
public:
    // 框架提供给外部使用，可以发布rpc方法的接口
    void NotifyService(google::protobuf::Service *service);

    void Run();

private:
    std::unique_ptr<muduo::net::TcpServer> tcpserverPtr_;
    muduo::net::EventLoop eventLoop_;

private:
    void OnConnection(const muduo::net::TcpConnectionPtr &conn);
    void OnMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer* buf, muduo::Timestamp t);
};
 