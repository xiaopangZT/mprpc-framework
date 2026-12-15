#pragma once

#include "mprpc_config.h"

class MprpcApplication {
public:
    static MprpcApplication &GetInstance();
    void Init(int argc, char **argv);
    MprpcConfig &GetConfig();
    void print();

private:
    MprpcApplication() {}
    MprpcApplication(const MprpcApplication&) = delete;
    MprpcApplication(MprpcApplication &&) = delete;

private:
    MprpcConfig config_;
};

