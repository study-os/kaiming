#ifndef KMCOMMON_UTILS_H
#define KMCOMMON_UTILS_H

#include <errno.h>
#include <filesystem>
#include <functional>
#include <gio/gio.h>
#include <sys/wait.h>
#include <string>
#include <chrono>
#include <thread>
#include <mutex>

#include "KMConfigData.h"
#include "KMCrun.h"
#include "KMLogger.h"
#include "KMStringUtils.h"
#include "KMProcessUtils.h"
#include "KMJsonHelper.h"

namespace fs = std::filesystem;

typedef std::function<void(void *, const char *)> callback;
static std::mutex mtx;

static void runGtaskCommand(GTask *task, const std::string &command, const std::string &pwd, callback cb, void *args)
{
    // 回调函数不能为空
    if (!cb)
        return;

    int pipeFD[2];
    if (pipe(pipeFD) == -1)
    {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "create pipe failed");
        return;
    }

    auto pipeGuard = std::unique_ptr<int, void (*)(int *)>(pipeFD, [](int *fds) {
        close(fds[0]);
        close(fds[1]);
    });

    pid_t pid = fork();
    if (pid == -1)
    {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "fork failed");
        return;
    }

    if (pid == 0)
    {
        close(pipeFD[0]);
        dup2(pipeFD[1], STDOUT_FILENO);
        dup2(pipeFD[1], STDERR_FILENO);
        close(pipeFD[1]);
        if (!pwd.empty())
        {
            if (chdir(pwd.c_str()) != 0)
            {
                KMInfo(std::string("chdir failed: ") + strerror(errno));
            }
        }

        std::string cmd = command;
        std::vector<std::string> splits = KMStringUtils::splitString(command, " ");
        std::string cmdpath = splits.front();
        if (!cmdpath.empty() && !fs::exists(cmdpath))
        {
            fs::path tmp(cmdpath);
            cmd = tmp.filename().string();
            for (int i = 1; i < splits.size(); ++i)
            {
                cmd += " " + splits[i];
            }
        }
        const char *sh = "/bin/bash";
        const char *args[] = { sh, "-c", cmd.c_str(), nullptr };
        execv(sh, const_cast<char *const *>(args));
        KMError("exec command failed !");
        exit(EXIT_FAILURE);
    }
    else
    {
        close(pipeFD[1]);
        char buffer[256] = { 0 };
        ssize_t count = 0;
        std::string line;

        while ((count = read(pipeFD[0], buffer, sizeof(buffer))) > 0)
        {
            for (ssize_t i = 0; i < count; ++i)
            {
                char c = buffer[i];
                if (c == '\r')
                {
                    // 遇到回车，表示覆盖当前行
                    cb(args, line.c_str());
                    line.clear();
                }
                else if (c == '\n')
                {
                    cb(args, line.c_str());
                    line.clear();
                }
                else
                {
                    line += c;
                }
            }
        }

        if (!line.empty())
        {
            cb(args, line.c_str());
        }

        close(pipeFD[0]);

        // 等待子进程结束
        int status = 0;
        waitpid(pid, &status, 0);
        GString *output = g_string_new(nullptr);
        g_string_append_printf(output, "\nexit code: %d\n", WEXITSTATUS(status));
        g_task_return_pointer(task, g_string_free(output, false), g_free);
    }
}

/**
 * @brief 获取ps信息
 * @param psInfos 获取的ps信息结构
 */
static void getPsInfo(KMPSInfoList &psInfos , std::string targetAppid = "" , bool isFind = false)
{
    std::string dir = "/run/crun";
    if (!fs::exists(dir))
        return;

    {
        std::lock_guard<std::mutex> lock(mtx);
        for (auto const &entry : fs::directory_iterator(dir))
        {
            std::string cid = entry.path().filename().string();
            if (cid.empty())
                continue;

            if (cid == ".cache")
                continue; // 跳过缓存目录

            if (cid.find("crun") != std::string::npos)
                continue; // 只处理开明相关的容器

            std::string crunDir = entry.path().string();

            // 解析status文件，获取pid,bundle
            std::string statusDir = dir + "/" + cid + "/status";
            if (!fs::exists(statusDir))
            {
                std::error_code ec;
                fs::remove_all(crunDir, ec);
                continue;
            }

            nlohmann::json j = KMJsonHelper::loadFile(statusDir);
            int64_t pid = j["pid"];
            std::string path = j["bundle"];
            std::error_code ec;
            // 用kill系统命令判断这个容器是否在运行中
            if (kill(pid, 0) == -1)
            {
                fs::remove_all(crunDir, ec);
                continue;
            }

            // 获取appid
            std::string appid;
            std::string appidFile = dir + "/" + cid + "appid";
            if (fs::exists(appidFile) && fs::is_symlink(appidFile))
            {
                appid = fs::read_symlink(appidFile, ec);
                // char buffer[PATH_MAX];
                // appid = readlink(appidFile.c_str(), buffer, sizeof(buffer));
            }
            else
            {
                //解析config.json文件，获取appid,兼容老版本,新版本不会走此分支
                std::string configDir = dir + "/" + cid + "/config.json";
                if (fs::exists(configDir))
                {
                    nlohmann::json config = KMJsonHelper::loadFile(configDir);
                    if (config.is_null())
                    {
                        continue;
                    }
                    if (config.contains("annotations") && config["annotations"].contains("kaiming.app.id"))
                    {
                        appid = config["annotations"]["kaiming.app.id"];
                    }
                }
            }

            if (appid.empty())
            {
                continue;
            }
            KMPSInfoItem item;
            item.cid = cid;
            item.pid = pid;
            item.path = path;
            item.appid = appid;
            psInfos.infolist.emplace_back(item);
            if (isFind && appid == targetAppid)
            {    
                break;
            }
        }
    }
}

/**
 * @brief brief 获取当前运行的进程信息，并以 JSON 格式返回。
 * @param[out] ret 返回状态，0 表示成功，-1 表示失败。
 * @param[out] msg 如果成功，包含 JSON 字符串；失败时包含错误描述。
 * @return true 表示成功；false 表示失败。
 */
static bool ps(int &ret, std::string &msg)
{
    KMPSInfoList info;
    getPsInfo(info);
    try
    {
        ret = 0;
        nlohmann::json j = info;
        msg = j.dump();
    }
    catch (...)
    {
        ret = -1;
        msg = "Failed to convert PS info to JSON format.";
        return false;
    }

    return true;
}

static void clearBackendProc(const std::string &nsid)
{
    if (nsid.empty())
        return;

    while (true)
    {
        std::string command = "lsns -n -o NS,PID -t uts | grep " + nsid + " | awk '{print $NF}'";
        std::string pid = KMProcessUtils::execCmd(command.c_str()).first;
        if (!pid.empty())
        {
            kill(std::stoi(pid), SIGKILL);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        else
        {
            break;
        }
    }
}

/**
 * @brief 停止正在运行的容器
 * @param[out] ret 返回状态码，成功为 0，失败为 -1。
 * @param[out] msg 若成功则为空，失败时包含错误信息（如未找到目标进程）。
 * @param[in] appid 可为应用 ID、进程 ID 或容器 ID
 * @return true 表示成功终止目标进程；false 表示未找到对应进程或执行失败。
 */
static bool kmkill(int &ret, std::string &msg, const std::string &appid)
{
    KMPSInfoList info;
    getPsInfo(info);
    bool bFind = false;
    for (auto &item : info.infolist)
    {
        if (item.appid == appid || std::to_string(item.pid) == appid || item.cid == appid)
        {
            bFind = true;
            std::string command = "lsns -n -t uts | grep " + appid + " | awk '{print $1}'";
            std::string nsid = KMProcessUtils::execCmd(command.c_str()).first;
            KMDebug("namespace id: " + nsid);
            std::vector<std::string> killArgs = { "kill", "-a", item.cid, "SIGKILL" };
            if (!KMCrun::exec(killArgs))
            {
                ret = -1;
                msg = "can not kill " + appid;
                KMError(msg);
            }
            killArgs = { "delete", "-f", item.cid };
            if (!KMCrun::exec(killArgs))
            {
                ret = -1;
                msg = "can not delete " + appid;
                KMError(msg);
            }

            clearBackendProc(nsid);
        }
    }

    if (!bFind)
    {
        ret = -1;
        msg = "[kill] can not find " + appid;
        return false;
    }

    ret = 0;
    msg.clear();

    return true;
}

/**
 * @brief 查询运行状态
 * @param[out] ret 返回状态码，成功为 0，失败为 -1。
 * @param[out] msg 若成功则为空，失败时包含错误信息（如未找到目标进程）。
 * @param[in] appid 可为应用 ID、进程 ID 或容器 ID
 * @return true 表示成功终止目标进程；false 表示未找到对应进程或执行失败。
 */
static bool getRunStatus(const std::string &appid, const std::string &uid, std::string &cid)
{
    KMPSInfoList info;
    getPsInfo(info, appid, true);
    for (const auto &item : info.infolist)
    {
        if (item.appid == appid)
        {
            std::error_code ec;
            std::string runDir;
            runDir.append("/run/user/").append(uid).append("/kaiming/").append(appid).append("/").append(item.cid);
            if (fs::exists(runDir, ec))
            {
                KMDebug(appid + " already running!");
                cid = item.cid;
                return true;
            }
        }
    }

    return false;
}

/**
 * @brief 获取子目录
 * @param path 路径
 * @return 返回子目录路径
 */
std::string getSingleSubdirectory(const std::string &path)
{
    std::error_code ec;
    if (!fs::exists(path, ec))
    {
        return {};
    }

    for (const auto &entry : fs::directory_iterator(path, ec))
    {
        if (entry.is_directory(ec))
        {
            return entry.path().filename().string();
        }
    }

    return {};
}

static void runPost(const std::string &appid, const std::string &cid)
{
    if (appid.empty() || cid.empty())
    {
        return;
    }

    // 设置appid信息
    std::error_code ec;
    std::string crunDir = "/run/crun/" + cid;
    std::string appidFile = crunDir + "/appid";
    if (fs::exists(crunDir, ec) && !fs::exists(appidFile))
    {
        fs::create_symlink(appid, appidFile, ec);
    }
}

#endif // KMCOMMON_UTILS_H