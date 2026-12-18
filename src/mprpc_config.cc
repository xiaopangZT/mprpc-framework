#include "mprpc_config.h"
#include "logger.h"

#include <fstream>
#include <iostream>

// 去除字符串前后的空格
std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

bool MprpcConfig::loadConfigFile(const char* file) {
    if (file == nullptr) {
        return false;
    }

    std::ifstream in(file);
    if (!in) {
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const auto pos = line.find('=');
        if (pos == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, pos));
        if (key.empty()) {
            continue;
        }

        config_table_[key] = trim(line.substr(pos+1));
    }
    return !in.bad();
}

std::string MprpcConfig::getConfigItem(std::string key) {
    auto it = config_table_.find(key);

    // 没有找到配置项
    if (it == config_table_.end()) {
        return "";
    }

    return it->second;
}

void MprpcConfig::printConfigItems() {
    for (auto it : config_table_) {
        LOG_INFO("key:%s, value:%s", it.first.c_str(), it.second.c_str());
    }
}