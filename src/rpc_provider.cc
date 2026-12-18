#include "rpc_provider.h"

#include <functional>
#include <string>
#include <thread>

#include "mprpc_application.h"
#include "logger.h"
#include "muduo/net/InetAddress.h"
#include "rpcheader.pb.h"
#include "zookeeperutil.h"

void RpcProvider::NotifyService(google::protobuf::Service *service) {
    ServiceInfo service_info;

    const google::protobuf::ServiceDescriptor *pserviceDesc = service->GetDescriptor();
    // 获取服务对象的名字
    std::string service_name = pserviceDesc->name();
    int methodCnt = pserviceDesc->method_count();

    for (int i = 0; i < methodCnt; i++) {
        const google::protobuf::MethodDescriptor *pmethodDesc = pserviceDesc->method(i);
        std::string method_name = pmethodDesc->name();

        service_info.m_methodMap.insert({method_name, pmethodDesc});
    }

    service_info.m_service = service;
    serviceMap_.insert({service_name, service_info});
}

void RpcProvider::Run() {
    std::string ip = MprpcApplication::GetInstance().GetConfig().getConfigItem("rpcserverip");
    uint16_t port = atoi(MprpcApplication::GetInstance().GetConfig().getConfigItem("rpcserverport").c_str());
    muduo::net::InetAddress address(ip, port);

    muduo::net::TcpServer server(&eventLoop_, address, "rpc_server");
    server.setConnectionCallback(std::bind(&RpcProvider::OnConnection, this, std::placeholders::_1));
    server.setMessageCallback(
        std::bind(&RpcProvider::OnMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    server.setThreadNum(std::thread::hardware_concurrency());

    // 把当前rpc节点上要发布的服务全部注册到zk上，让rpc client可以从zk上发现服务
    // zkCli 要一直活到 loop() 结束：session 断开后，下面的临时节点会被 zk 自动删除
    ZkClient zkCli;
    zkCli.Start();
    const std::string host_data = ip + ":" + std::to_string(port);
    for (auto &sp : serviceMap_) {
        // service_name 为永久性节点
        std::string service_path = "/" + sp.first;
        zkCli.Create(service_path.c_str(), nullptr, 0);
        for (auto &mp : sp.second.m_methodMap) {
            // service_name/method_name 为临时性节点，存放该方法所在的 ip:port
            std::string method_path = service_path + "/" + mp.first;
            zkCli.Create(method_path.c_str(), host_data.c_str(), host_data.size(), ZOO_EPHEMERAL);
        }
    }

    server.start();
    eventLoop_.loop();
}

void RpcProvider::OnConnection(const muduo::net::TcpConnectionPtr &conn) {
    if (conn->connected()) {
        LOG_INFO("new connect: %s", conn->localAddress().toIpPort().c_str());
    } else {
        LOG_INFO("client disconnect");
        conn->shutdown();
    }
}

void RpcProvider::OnMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp t) {
    std::string recv_buf = buf->retrieveAllAsString();

    // 读取头部长度
    uint32_t header_size = 0;
    recv_buf.copy((char *)&header_size, 4, 0);

    std::string rpc_header_str = recv_buf.substr(4, header_size);
    mprpc::RpcHeader rpcHeader;
    std::string service_name;
    std::string method_name;
    uint32_t args_size;

    if (rpcHeader.ParseFromString(rpc_header_str)) {
        service_name = rpcHeader.service_name();
        method_name = rpcHeader.method_name();
        args_size = rpcHeader.args_size();
    } else {
        LOG_ERR("rpc header parse error! header_size:%u", header_size);
        return;
    }

    std::string args_str = recv_buf.substr(4 + header_size, args_size);

    // 记录调试信息（header 和参数是二进制序列化数据，只记录长度）
    LOG_INFO("recv rpc request: service:%s method:%s header_size:%u args_size:%u", service_name.c_str(),
             method_name.c_str(), header_size, args_size);

    auto it = serviceMap_.find(service_name);
    if (it == serviceMap_.end()) {
        LOG_ERR("%s is not exist!", service_name.c_str());
        return;
    }

    auto mit = it->second.m_methodMap.find(method_name);
    if (mit == it->second.m_methodMap.end()) {
        LOG_ERR("%s:%s is not exist!", service_name.c_str(), method_name.c_str());
        return;
    }

    google::protobuf::Service *service = it->second.m_service;
    const google::protobuf::MethodDescriptor *method = mit->second;

    // 生成rpc方法调用的请求request和响应response参数
    google::protobuf::Message *request = service->GetRequestPrototype(method).New();
    if (!request->ParseFromString(args_str)) {
        LOG_ERR("request parse error! service:%s method:%s args_size:%u", service_name.c_str(), method_name.c_str(), args_size);
        return;
    }

    google::protobuf::Message *response = service->GetResponsePrototype(method).New();
    google::protobuf::Closure *done =
        google::protobuf::NewCallback<RpcProvider, const muduo::net::TcpConnectionPtr &, google::protobuf::Message *>(
            this, &RpcProvider::SendRpcResponse, conn, response);

    service->CallMethod(method, nullptr, request, response, done);
}

// Closure的回调操作，用于序列化rpc的响应和网络发送
void RpcProvider::SendRpcResponse(const muduo::net::TcpConnectionPtr &conn, google::protobuf::Message *response) {
    std::string response_str;
    if (response->SerializeToString(&response_str))  // response进行序列化
    {
        // 序列化成功后，通过网络把rpc方法执行的结果发送会rpc的调用方
        conn->send(response_str);
    } else {
        LOG_ERR("serialize response_str error!");
    }
    conn->shutdown();  // 模拟http的短链接服务，由rpcprovider主动断开连接
}
