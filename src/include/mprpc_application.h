#pragma once

#include "mprpc_config.h"

class MprpcApplication {
public:
    void Init(int argc, char **argv);
    static MprpcApplication &GetInstance();
    void print();

private:
    MprpcApplication() {}
    MprpcApplication(const MprpcApplication&) = delete;
    MprpcApplication(MprpcApplication &&) = delete;

private:
    MprpcConfig config_;
};

