#include "mprpc_application.h"
#include "logger.h"
#include <iostream>
#include <unistd.h>

void ShowArgsHelp() {
    std::cout << "format: command -i <configfile>" << std::endl;
}

MprpcApplication& MprpcApplication::GetInstance() {
    static MprpcApplication app;
    return app;
}

void MprpcApplication::Init(int argc, char** argv) {
    if (argc < 2) {
        ShowArgsHelp();
        exit(EXIT_FAILURE);
    }

    int c = 0;
    std::string config_file;
    while ((c = getopt(argc, argv, ":i:")) != -1) {
        switch (c) {
            case 'i':
                config_file = optarg;
                break;
            case '?':
            case ':':
                ShowArgsHelp();
                exit(EXIT_FAILURE);
            default:
                break;
        }
    }

    // 解析配置文件
    if (!config_.loadConfigFile(config_file.c_str())) {
        LOG_ERR("parse configuration file error!!! file:%s", config_file.c_str());
        exit(EXIT_FAILURE);
    }
}

void MprpcApplication::print() {
    config_.printConfigItems();
}

MprpcConfig& MprpcApplication::GetConfig() {
    return config_;
}