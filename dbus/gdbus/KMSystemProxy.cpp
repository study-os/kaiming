/*
 * Copyright (c) KylinSoft Co., Ltd. 2024. All rights reserved.
 *
 * kaiming is licensed under the GPL v2.0+.
 *
 * See the LICENSE file for more details.
 */
/**
 * @brief main.cpp
 */

#include <gio/gio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <poll.h>
#include <pwd.h>
#include <grp.h>
#include <fcntl.h>
#include <signal.h>
#include <filesystem>
#include <vector>
#include <string>
#include <memory>
#include <fstream>

#include "common/KMLogger.h"
#include "dbus/kmsystemproxy.h"

namespace fs = std::filesystem;

#define KAIMING_DBUS_SERVICE "org.kaiming.proxy"
#define KAIMING_DBUS_PATH "/org/kaiming/proxy"
#define KAIMING_DBUS_INTERFACE "org.kaiming.proxy.system"

struct StartBinaryTask
{
    gint userId;
    std::string command;
};

class KMSystemProxy
{
private:
    static void executeAsRoot(const std::string &command)
    {
        // 清理并设置最小化的root环境
        //  clearenv();
        //  setenv("PATH", "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", 1);
        //  setenv("HOME", "/root", 1);
        //  setenv("USER", "root", 1);
        //  setenv("LOGNAME", "root", 1);
        //  setenv("LANG", "zh_CN.UTF-8", 1);

        std::vector<char *> argv = {
            const_cast<char *>("/bin/bash"),
            const_cast<char *>("-c"),
            const_cast<char *>(command.c_str()),
            nullptr
        };

        execv(argv[0], argv.data());
        KMError("root用户执行失败！");
        _exit(1);
    }

    static void runCommandAsUser(gint userId, const std::string &command, GTask *task)
    {
        int pipeFD[2];
        if (pipe(pipeFD) == -1)
        {
            g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "创建管道失败");
            return;
        }

        auto pipeGuard = std::unique_ptr<int, void (*)(int *)>(
            pipeFD, [](int *fds) {
                close(fds[0]);
                close(fds[1]);
            });

        pid_t pid = fork();
        if (pid == -1)
        {
            g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "fork失败");
            return;
        }

        if (pid == 0)
        { // 子进程
            close(pipeFD[0]);
            dup2(pipeFD[1], STDOUT_FILENO);
            dup2(pipeFD[1], STDERR_FILENO);
            close(pipeFD[1]);

            if (userId == 0)
            {
                executeAsRoot(command);
            }
        }
        else
        { // 父进程
            close(pipeFD[1]);
            GString *output = g_string_new(nullptr);
            char buffer[256];
            ssize_t count;

            while ((count = read(pipeFD[0], buffer, sizeof(buffer) - 1)) > 0)
            {
                buffer[count] = '\0';
                g_string_append(output, buffer);
            }
            close(pipeFD[0]);

            int status = 0;
            waitpid(pid, &status, 0);
            if (WIFEXITED(status) && WEXITSTATUS(status) != 0)
            {
                g_string_append_printf(output, "\n进程退出码: %d\n", WEXITSTATUS(status));
            }

            g_task_return_pointer(task, g_string_free(output, FALSE), g_free);
        }
    }

public:
    static void onStartBinaryAsync(GTask *task, gpointer, gpointer taskData, GCancellable *)
    {
        auto *data = static_cast<StartBinaryTask *>(taskData);
        kmlogger.info("[DBus] UID: %d, 命令: %s", data->userId, data->command.c_str());
        runCommandAsUser(data->userId, data->command, task);
    }

    static void onStartBinaryDone(GObject *, GAsyncResult *res, gpointer userData)
    {
        GTask *task = G_TASK(res);
        GDBusMethodInvocation *invocation =
            G_DBUS_METHOD_INVOCATION(g_task_get_source_object(task));
        GError *error = nullptr;
        gchar *result = static_cast<gchar *>(g_task_propagate_pointer(task, &error));

        if (error)
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_error_free(error);
        }
        else
        {
            proxy_system_complete_start_binary_as_user(
                PROXY_SYSTEM(userData), invocation, result);
            g_free(result);
        }
    }

    static gboolean onHandleStartBinaryAsUser(
        ProxySystem *, GDBusMethodInvocation *invocation,
        gint uid, const gchar *binary, gpointer userData)
    {
        auto *data = new StartBinaryTask{ uid, binary };
        GTask *task = g_task_new(invocation, nullptr, onStartBinaryDone, userData);
        g_task_set_task_data(task, data, [](gpointer d) {
            delete static_cast<StartBinaryTask *>(d);
        });
        g_task_run_in_thread(task, onStartBinaryAsync);
        return TRUE;
    }
};

static void onBusAcquired(GDBusConnection *connection, const gchar *, gpointer)
{
    ProxySystem *interface = proxy_system_skeleton_new();
    g_signal_connect(interface, "handle-start-binary-as-user",
                     G_CALLBACK(KMSystemProxy::onHandleStartBinaryAsUser), nullptr);

    GError *error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(interface),
                                          connection, KAIMING_DBUS_PATH, &error))
    {
        g_warning("导出接口失败: %s", error->message);
        g_error_free(error);
    }
}

int main()
{
    GMainLoop *loop = g_main_loop_new(nullptr, FALSE);
    guint ownerId = g_bus_own_name(
        G_BUS_TYPE_SYSTEM,
        KAIMING_DBUS_SERVICE,
        G_BUS_NAME_OWNER_FLAGS_NONE,
        onBusAcquired,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    g_main_loop_run(loop);
    g_bus_unown_name(ownerId);
    g_main_loop_unref(loop);
    return 0;
}