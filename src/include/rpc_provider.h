#pragma once

#include <google/protobuf/service.h>

class RpcProvider {
public:
    // 框架提供给外部使用，可以发布rpc方法的接口
    void NotifyService(google::protobuf::Service *service);

    void Run();
};
 