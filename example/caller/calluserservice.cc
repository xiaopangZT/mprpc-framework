#include <iostream>

#include "mprpc_application.h"
#include "mprpc_channel.h"
#include "mprpc_controller.h"
#include "../user.pb.h"

int main(int argc, char **argv) {
    // 整个程序启动以后，想使用mprpc框架来享受rpc服务调用，一定需要先调用框架的初始化函数（只初始化一次）
    MprpcApplication::GetInstance().Init(argc, argv);

    // 演示调用远程发布的rpc方法Login
    // 注意：不能写成 UserServiceRpc_Stub stub(); 那是函数声明（最令人头疼的解析），不是对象定义
    MprpcChannel channel;
    fixbug::UserServiceRpc_Stub stub(&channel);

    // rpc方法的请求参数
    fixbug::LoginRequest request;
    request.set_name("zhang san");
    request.set_pwd("123456");

    // rpc方法的响应
    fixbug::LoginResponse response;

    // 控制对象，用来获取调用过程中的错误信息
    MprpcController controller;

    // 以同步的方式发起rpc调用请求：所有rpc方法调用最终都会走到 MprpcChannel::CallMethod
    // 最后一个参数 done 传 nullptr，表示同步调用
    stub.Login(&controller, &request, &response, nullptr);

    // 一次rpc调用完成，读调用的结果
    if (controller.Failed()) {
        std::cout << "rpc call failed: " << controller.ErrorText() << std::endl;
        return 1;
    }

    if (0 == response.result().errcode()) {
        std::cout << "rpc login response success: " << response.success() << std::endl;
    } else {
        std::cout << "rpc login response error: " << response.result().errmsg() << std::endl;
    }

    return 0;
}
