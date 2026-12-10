#include "test.pb.h"
#include <iostream>
#include <string>

using namespace fixbug;

void test0() {
    LoginRequest req;
    req.set_name("xiaopang");
    req.set_pwd("123456");

    // 序列化
    std::string send_str;
    if (req.SerializeToString(&send_str)) {
        std::cout << send_str << std::endl;
    }

    // 反序列化
    LoginRequest reqB;
    if (reqB.ParseFromString(send_str)) {
        std::cout << reqB.name() << std::endl;
        std::cout << reqB.pwd() << std::endl;
    }
}

void test1() {
    LoginResponse rsp;
    ResultCode *retCode = rsp.mutable_result();
    retCode->set_errcode(-1);
    retCode->set_errmsg("error");

    GetFriendListsResponse rsp1;

    User *user1 = rsp1.add_friend_list();
    user1->set_name("1");
    user1->set_age(23);
    user1->set_sex(User::MAN);

    User *user2 = rsp1.add_friend_list();
    user2->set_name("2");
    user2->set_age(23);
    user2->set_sex(User::WOMAN);

    std::cout << rsp1.friend_list_size() << std::endl;
}

int main() {
    

    return 0;
}