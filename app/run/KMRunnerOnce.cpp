/*
 * Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
 *
 * kaiming is licensed under the GPL v2.0+.
 *
 * See the LICENSE file for more details.
 */

#include "KMRunnerOnce.h"

#include "common/KMLogger.h"
#include "common/KMUtil.h"
#include "common/KMConfigData.h"
#include "common/KMCrun.h"

/**
 * @brief 应用是否已运行
 * @return true 成功 false 失败
 */
bool KMRunnerOnce::isAlreadyRun(const std::string &appId, std::string &containerid)
{
    if (appId.empty())
    {
        return false;
    }

    uint uid = getuid();
    std::string runDir = std::string("/run/user/") + std::to_string(uid) + std::string("/kaiming/") + appId;
    if (!fs::exists(runDir))
    {
        return false;
    }
    if (fs::is_empty(runDir))
    {
        return false;
    }

    vector<ContainerListItem> items;
    vector<string> args = { "list", "--format=json" };
    if (!KMCrun::exec<vector<ContainerListItem>>(args, items))
    {
        return false;
    }

    for (const auto &item : items)
    {
        std::string containerId = fs::path(item.bundle).filename().string();
        if (item.status == "stopped")
        {
            std::string crunDir = (uid == 0) ? std::string("/run/crun/") + containerId : std::string("/run/user/") + std::to_string(uid) + "/crun/" + containerId;
            if (fs::exists(crunDir))
            {
                std::error_code ec;
                fs::remove_all(crunDir, ec);
            }
            continue;
        }
        std::string appid = fs::path(item.bundle).parent_path().filename().string();
        if (appid == appId)
        {
            containerid = containerId;
            return true;
        }
    }

    return false;
}

/**
 * @brief 再次运行
 * @param containerid 容器id
 * @param commandArgs 运行命令及参数
 * @return true 成功 false 失败
 */
bool KMRunnerOnce::runOnce(const std::string &containerid, const std::string &commandArgs)
{
    if (commandArgs.empty())
    {
        KMError("run command is empty");
        return false;
    }

    std::string user = std::string("--user=") + to_string(getuid()) + std::string(":") + to_string(getgid());
    vector<std::string> enterArgs = { "exec", user, containerid };
    enterArgs.emplace_back("/bin/bash");
    enterArgs.emplace_back("--login");
    enterArgs.emplace_back("-e");
    enterArgs.emplace_back("-c");
    enterArgs.emplace_back(commandArgs);

    if (!KMCrun::exec(enterArgs, false))
    {
        KMError("crun exec commands failds");
        return false;
    }

    return true;
}