#pragma once

#include <google/protobuf/descriptor.h>
#include <google/protobuf/service.h>
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <memory>
#include <string>
#include <unordered_map>


class RpcProvider {
public:
    // 框架提供给外部使用，可以发布rpc方法的接口
    void NotifyService(google::protobuf::Service *service);

    void Run();

private:
    std::unique_ptr<muduo::net::TcpServer> tcpserverPtr_;
    muduo::net::EventLoop eventLoop_;

    struct ServiceInfo {
        google::protobuf::Service *m_service;
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor*> m_methodMap;
    };

    std::unordered_map<std::string, ServiceInfo> serviceMap_;
    
private:
    void OnConnection(const muduo::net::TcpConnectionPtr &conn);
    void OnMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp t);
    void SendRpcResponse(const muduo::net::TcpConnectionPtr& conn, google::protobuf::Message *response);
};
 