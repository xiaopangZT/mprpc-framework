#pragma once

#include <unordered_map>
#include <string>

class MprpcConfig {
public:
    bool loadConfigFile(const char *file);
    std::string getConfigItem(std::string key);
    void printConfigItems();
private:
    std::unordered_map<std::string, std::string> config_table_;
};