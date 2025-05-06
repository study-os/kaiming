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
#include <stdlib.h>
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
#include "dbus/kmsessionproxy.h"

// D-Bus 名称和路径定义
#define KAIMING_DBUS_SERVICE "org.kaiming.proxy"
#define KAIMING_DBUS_PATH "/org/kaiming/proxy"
#define KAIMING_DBUS_INTERFACE "org.kaiming.proxy.session"

struct StartBinaryTask
{
    gint userId;
    std::string command;
};

struct XdgOpenTask
{
    gchar *arg_name;
};

class KMSessionProxy
{
public:
    KMSessionProxy(){};
    ~KMSessionProxy(){};

    static void on_handle_xdg_open(ProxySession *object,
                                   GDBusMethodInvocation *invocation,
                                   const gchar *arg_name, gpointer user_data)
    {
        auto *data = new XdgOpenTask{ g_strdup(arg_name) };
        GTask *task = g_task_new(invocation, nullptr, on_xdg_open_done, object);
        g_task_set_task_data(task, data, [](gpointer d) {
            auto *ptr = static_cast<XdgOpenTask *>(d);
            g_free(ptr->arg_name);
            delete ptr;
        });
        g_task_run_in_thread(task, on_xdg_open_async);
    }

    static void on_xdg_open_async(GTask *task, gpointer, gpointer task_data, GCancellable *)
    {
        auto *data = static_cast<XdgOpenTask *>(task_data);
        const gchar *arg_name = data->arg_name;

        g_autofree gchar *local_path = NULL;

        if (g_str_has_prefix(arg_name, "file://"))
        {
            local_path = g_filename_from_uri(arg_name, NULL, NULL);
            if (local_path == NULL)
            {
                g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "Invalid file:// URI.");
                return;
            }
        }
        else
        {
            local_path = g_strdup(arg_name);
        }

        GError *error = NULL;

        if (g_str_has_prefix(local_path, "http://") ||
            g_str_has_prefix(local_path, "https://") ||
            g_file_test(local_path, G_FILE_TEST_EXISTS))
        {
            g_autofree gchar *command = g_strdup_printf("xdg-open \"%s\"", local_path);
            if (!g_spawn_command_line_async(command, &error))
            {
                g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "Failed to run xdg-open: %s", error->message ? error->message : "Unknown error");
                g_error_free(error);
                return;
            }

            kmlogger.info("Opened via xdg-open: %s", local_path);
            g_task_return_boolean(task, TRUE);
            return;
        }

        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "Invalid path or file does not exist.");
    }

    static void on_xdg_open_done(GObject *, GAsyncResult *res, gpointer user_data)
    {
        GTask *task = G_TASK(res);
        GDBusMethodInvocation *invocation = G_DBUS_METHOD_INVOCATION(g_task_get_source_object(task));
        GError *error = nullptr;

        if (!g_task_propagate_boolean(task, &error))
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            KMError(error->message);
            g_error_free(error);
        }
        else
        {
            proxy_session_complete_xdg_open(PROXY_SESSION(user_data), invocation);
        }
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

            std::vector<char *> argv = {
                const_cast<char *>("/bin/bash"),
                const_cast<char *>("-c"),
                const_cast<char *>(command.c_str()),
                nullptr
            };
            execv("/bin/bash", argv.data());
            KMError("普通用户执行失败！");
            _exit(1);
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

    static void onStartBinaryAsync(GTask *task, gpointer, gpointer taskData, GCancellable *)
    {
        auto *data = static_cast<StartBinaryTask *>(taskData);
        kmlogger.info("[DBus] UID: %d, 命令: %s", data->userId, data->command.c_str());
        runCommandAsUser(data->userId, data->command, task);
    }

    static void onStartBinaryDone(GObject *, GAsyncResult *res, gpointer userData)
    {
        GTask *task = G_TASK(res);
        GDBusMethodInvocation *invocation = G_DBUS_METHOD_INVOCATION(g_task_get_source_object(task));
        GError *error = nullptr;
        gchar *result = static_cast<gchar *>(g_task_propagate_pointer(task, &error));

        if (error)
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_error_free(error);
        }
        else
        {
            proxy_session_complete_start_binary_as_user(
                PROXY_SESSION(userData), invocation, result);
            g_free(result);
        }
    }

    static gboolean onHandleStartBinaryAsUser(
        KMSessionProxy *, GDBusMethodInvocation *invocation,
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

// 当总线获取成功时的回调
static void on_bus_acquired(GDBusConnection *connection, const gchar *name,
                            gpointer user_data)
{
    GError *error = NULL;
    // 获取 KMSessionServerAdaptor 实例
    KMSessionProxy *handler =
        static_cast<KMSessionProxy *>(user_data);
    // 创建一个新的 Service 对象  需与xml自动生成的.c中的一致
    ProxySession *service = proxy_session_skeleton_new();
    // 将 Service 对象的方法调用与 KMSessionServerAdaptor 的方法连接起来
    // "on_handle_xdg-open"需与xml自动生成的.c中的一致
    g_signal_connect(service, "handle-xdg-open",
                     G_CALLBACK(KMSessionProxy::on_handle_xdg_open),
                     handler);

    g_signal_connect(service, "handle-start-binary-as-user",
                     G_CALLBACK(KMSessionProxy::onHandleStartBinaryAsUser), nullptr);
    // 将 Service 对象导出到 D-Bus 连接上
    g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(service),
                                     connection, KAIMING_DBUS_PATH, &error);
    if (error)
    {
        KMError("Failed to export xdg-open interface.");
        g_clear_error(&error);
    }
}

int main(int argc, char **argv)
{
    GMainLoop *loop;
    guint owner_id;

    // 创建 KMSessionProxy 实例
    KMSessionProxy handler;

    // 将 handler 作为 user_data 传递
    owner_id = g_bus_own_name(G_BUS_TYPE_SESSION, KAIMING_DBUS_SERVICE,
                              G_BUS_NAME_OWNER_FLAGS_NONE, on_bus_acquired, NULL,
                              NULL, &handler, NULL);

    kmlogger.info("test gdbus");

    // 创建主循环
    loop = g_main_loop_new(NULL, FALSE);
    // 进入循环
    g_main_loop_run(loop);

    // 取消 D-Bus 名称的所有权 释放资源
    g_bus_unown_name(owner_id);
    // 释放 GMainLoop 对象
    g_main_loop_unref(loop);

    return 0;
}