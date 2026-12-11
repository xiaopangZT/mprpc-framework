#include <iostream>
#include <string>

#include "mprpc_application.h"
#include "rpc_provider.h"
#include "../user.pb.h"

class UserService : public fixbug::UserServiceRpc {
public:
    bool Login(std::string name, std::string pwd) {
        std::cout << "doing local service: Login" << std::endl;
        std::cout << "name: " << name << " pwd:" << pwd << std::endl;
        return true;
    }

    void Login(::google::protobuf::RpcController* controller, const ::fixbug::LoginRequest* request,
               ::fixbug::LoginResponse* response, ::google::protobuf::Closure* done) override {
        std::string name = request->name();
        std::string pwd = request->pwd();

        bool ret = Login(name, pwd);

        // 把响应写入框架
        fixbug::ResultCode* code = response->mutable_result();
        code->set_errcode(0);
        code->set_errmsg("");
        response->set_success(ret);

        // 执行回调
        done->Run();
    }
};

int main(int argc, char** argv) {
    // 框架的使用
    MprpcApplication::GetInstance().Init(argc, argv);
    MprpcApplication::GetInstance().print();
    RpcProvider provider;
    provider.NotifyService(new UserService());

    provider.Run();
}
