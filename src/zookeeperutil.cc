#include "zookeeperutil.h"

#include <semaphore.h>

#include <iostream>

#include "mprpc_application.h"
#include "logger.h"

// 全局的watcher观察器   zkserver给zkclient的通知
void global_watcher(zhandle_t *zh, int type, int state, const char *path, void *watcherCtx) {
    if (type == ZOO_SESSION_EVENT) {
        if (state == ZOO_CONNECTED_STATE) {
            sem_t *sem = (sem_t *)zoo_get_context(zh);
            sem_post(sem);
        }
    }
}

ZkClient::ZkClient() : m_zhandle(nullptr) {}

ZkClient::~ZkClient() {
    if (m_zhandle != nullptr) {
        zookeeper_close(m_zhandle);
    }
}

void ZkClient::Start() {
    std::string host = MprpcApplication::GetInstance().GetConfig().getConfigItem("zookeeperip");
    std::string port = MprpcApplication::GetInstance().GetConfig().getConfigItem("zookeeperport");
    std::string connstr = host + ":" + port;

    // 屏蔽 zookeeper C 客户端自带的 INFO 日志（连接、会话、关闭等），只保留 ERROR 和 WARN 以上
    zoo_set_debug_level(ZOO_LOG_LEVEL_WARN);

    m_zhandle = zookeeper_init(connstr.c_str(), global_watcher, 30000, nullptr, nullptr, 0);
    if (nullptr == m_zhandle) {
        LOG_ERR("zookeeper_init error!");
        exit(EXIT_FAILURE);
    }

    sem_t sem;
    sem_init(&sem, 0, 0);
    zoo_set_context(m_zhandle, &sem);

    sem_wait(&sem);
    LOG_INFO("zookeeper_init success!");
}

void ZkClient::Create(const char *path, const char *data, int datalen, int state) {
    char path_buffer[128];
    int bufferlen = sizeof(path_buffer);
    int flag;

    flag = zoo_exists(m_zhandle, path, 0, nullptr);
    if (ZNONODE == flag) {
        flag = zoo_create(m_zhandle, path, data, datalen, &ZOO_OPEN_ACL_UNSAFE, state, path_buffer, bufferlen);

        if (flag == ZOK) {
            LOG_INFO("znode create success... path:%s", path);
        } else {
            LOG_ERR("znode create error... path:%s flag:%d", path, flag);
            exit(EXIT_FAILURE);
        }
    }
}

std::string ZkClient::GetData(const char *path) {
    char buffer[64] = {0};
    // 入参是缓冲区容量，出参是实际数据长度；zookeeper 不会补 '\0'，所以只给它 sizeof - 1
    int bufferlen = sizeof(buffer) - 1;

    int flag = zoo_get(m_zhandle, path, 0, buffer, &bufferlen, nullptr);
    if (flag != ZOK) {
        LOG_ERR("get znode error... path:%s", path);
        return "";
    }

    // 节点没有数据时 bufferlen 为 -1
    if (bufferlen <= 0) {
        return "";
    }
    return std::string(buffer, bufferlen);
}
