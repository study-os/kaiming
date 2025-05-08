input_file="/etc/.kylin-osinfo"

etc_path_ln="/etc"
lib_path_ln="/lib"
usr_share_ln="/usr/share"
bin_ln_V11="/opt/system/bin"
bin_ln_not_V11="/usr/bin"

# etc_path="/opt/system/conf"
etc_path="/etc"
lib_path="/opt/system/lib"
usr_share="/opt/system/resource"
bin_path="/opt/kaiming-tools/bin"

is_V11=0

if [ -e "$input_file" ]; then
    # 逐行读取输入文件
    while read -r line; do
        # 检查当前行是否包含特定字段
        if echo "$line" | grep -q "$specific_field"; then
            if echo "$line" | grep -q "V11"; then
                is_V11=1
            fi
        fi
    done < "$input_file"
fi

if [ $is_V11 -eq 0 ]; then

    # # 安装 run 运行所需文件，没有则会开启 dbus 失败
    # if [ ! -e "$etc_path_ln/systemd/system-environment-generators/60-kaiming" ]; then
    #     if [ ! -d "$etc_path_ln/systemd/system-environment-generators" ]; then
    #         mkdir -p "$etc_path_ln/systemd/system-environment-generators"
    #     fi
    #     ln -s "$etc_path/systemd/system-environment-generators/60-kaiming" "$etc_path_ln/systemd/system-environment-generators/60-kaiming" 
    # fi

    # # 安装 system dbus 运行所需文件，没有则会开启 dbus 失败
    # if [ ! -e "$etc_path_ln/dbus-1/system.d/org.kylin.kaiming.conf" ]; then
    #     if [ ! -d "$etc_path_ln/dbus-1/system.d" ]; then
    #         mkdir -p "$etc_path_ln/dbus-1/system.d"
    #     fi
    #     ln -s "$etc_path/dbus-1/system.d/org.kylin.kaiming.conf" "$etc_path_ln/dbus-1/system.d/org.kylin.kaiming.conf"
    # fi

    # # 安装 session dbus 运行所需文件，没有则会开启 dbus 失败
    # if [ ! -e "$etc_path_ln/dbus-1/session.d/org.kaiming.session.proxy.conf" ]; then
    #     if [ ! -d "$etc_path_ln/dbus-1/session.d" ]; then
    #         mkdir -p "$etc_path_ln/dbus-1/session.d"
    #     fi
    #     ln -s "$etc_path/dbus-1/session.d/org.kaiming.session.proxy.conf" "$etc_path_ln/dbus-1/session.d/org.kaiming.session.proxy.conf"
    # fi

        # # 安装 XDG_DATA_DIRS 环境变量设置脚本
    # if [ ! -e "$etc_path_ln/X11/Xsession.d/20kaiming" ]; then
    #     if [ ! -d "$etc_path_ln/X11/Xsession.d" ]; then
    #         mkdir -p "$etc_path_ln/X11/Xsession.d"
    #     fi
    #     ln -s "$etc_path/X11/Xsession.d/20kaiming" "$etc_path_ln/X11/Xsession.d/20kaiming"
    # fi

    # if [ ! -e "${etc_path_ln}/dbus-1/system.d/org.kaiming.system.proxy.conf" ]; then
    #     if [ ! -d "${etc_path_ln}/dbus-1/system.d" ]; then
    #         mkdir -p "${etc_path_ln}/dbus-1/system.d"
    #     fi
    #     ln -s "${etc_path}/dbus-1/system.d/org.kaiming.system.proxy.conf" "$etc_path_ln/dbus-1/system.d/org.kaiming.system.proxy.conf"
    # fi

    # if [ ! -e "$etc_path_ln/profile.d/kaiming.sh" ]; then
    #     if [ ! -d "$etc_path_ln/profile.d" ]; then
    #         mkdir -p "$etc_path_ln/profile.d"
    #     fi
    #     ln -s "$etc_path/profile.d/kaiming.sh" "$etc_path_ln/profile.d/kaiming.sh"
    # fi

    # if [ ! -e "$etc_path_ln/ostree/ostree.conf.d/60-kaimingenv.conf" ]; then
    #     if [ ! -d "$etc_path_ln/ostree/ostree.conf.d" ]; then
    #         mkdir -p "$etc_path_ln/ostree/ostree.conf.d"
    #     fi
    #     ln -s "$etc_path/ostree/ostree.conf.d/60-kaimingenv.conf" "$etc_path_ln/ostree/ostree.conf.d/60-kaimingenv.conf"
    # fi

    # if [ ! -e "$etc_path_ln/systemd/system.conf.d/kaiming-system-systemd.conf" ]; then
    #     if [ ! -d "$etc_path_ln/systemd/system.conf.d" ]; then
    #         mkdir -p "$etc_path_ln/systemd/system.conf.d"
    #     fi
    #     ln -s "$etc_path/systemd/system.conf.d/kaiming-system-systemd.conf" "$etc_path_ln/systemd/system.conf.d/kaiming-system-systemd.conf"
    # fi

    # if [ ! -e "$etc_path_ln/systemd/user.conf.d/kaiming-user-systemd.conf" ]; then
    #     if [ ! -d "$etc_path_ln/systemd/user.conf.d" ]; then
    #         mkdir -p "$etc_path_ln/systemd/user.conf.d"
    #     fi
    #     ln -s "$etc_path/systemd/user.conf.d/kaiming-user-systemd.conf" "$etc_path_ln/systemd/user.conf.d/kaiming-user-systemd.conf" 
    # fi

    # # 安装 kaiming 命令补全脚本
    # if [ ! -e "$etc_path_ln/bash_completion.d/kaiming_completion.sh" ]; then
    #     if [ ! -d "$etc_path_ln/bash_completion.d" ]; then
    #         mkdir -p "$etc_path_ln/bash_completion.d"
    #     fi
    #     ln -s "$etc_path/bash_completion.d/kaiming_completion.sh" "$etc_path_ln/bash_completion.d/kaiming_completion.sh" 
    # fi

    # 安装 system dbus 运行所需文件，没有则会开启 dbus 失败
    if [ ! -e "$lib_path_ln/systemd/system/org.kylin.kaiming.service" ]; then
        if [ ! -d "$lib_path_ln/systemd/system" ]; then
            mkdir -p "$lib_path_ln/systemd/system"
        fi
        ln -s "$lib_path/systemd/system/org.kylin.kaiming.service" "$lib_path_ln/systemd/system/org.kylin.kaiming.service"
    fi

    if [ ! -e "$lib_path_ln/systemd/system/org.kaiming.systemproxy.service" ]; then
        if [ ! -d "$lib_path_ln/systemd/system" ]; then
            mkdir -p "$lib_path_ln/systemd/system"
        fi
        ln -s "$lib_path/systemd/system/org.kaiming.systemproxy.service" "$lib_path_ln/systemd/system/org.kaiming.systemproxy.service"
    fi
    # 安装 session dbus systemd运行所需文件，没有则会开启 dbus 失败
    if [ ! -e "$lib_path_ln/systemd/user/org.kaiming.sessionsystemd.proxy.service" ]; then
        if [ ! -d "$lib_path_ln/systemd/user" ]; then
            mkdir -p "$lib_path_ln/systemd/user"
        fi
        ln -s "$lib_path/systemd/user/org.kaiming.sessionsystemd.proxy.service" "$lib_path_ln/systemd/user/org.kaiming.sessionsystemd.proxy.service"
    fi

    # 安装 session dbus 运行所需文件，没有则会开启 dbus 失败
    if [ ! -e "$usr_share_ln/dbus-1/services/org.kaiming.session.proxy.service" ]; then
        if [ ! -d "$usr_share_ln/dbus-1/services" ]; then
            mkdir -p "$usr_share_ln/dbus-1/services"
        fi
        ln -s "$usr_share/dbus-1/services/org.kaiming.session.proxy.service" "$usr_share_ln/dbus-1/services/org.kaiming.session.proxy.service"
    fi

    # 安装 kaiming-custom.xml
    if [ ! -e "$usr_share_ln/mime/packages/kaiming-custom.xml" ]; then
        if [ ! -d "$usr_share_ln/mime/packages" ]; then
            mkdir -p "$usr_share_ln/mime/packages"
        fi
        ln -s "$usr_share/mime/packages/kaiming-custom.xml" "$usr_share_ln/mime/packages/kaiming-custom.xml"
    fi

    #安装org.kylin.kaiming.policy
    if [ ! -e "$usr_share_ln/polkit-1/actions/org.kylin.kaiming.policy" ]; then
        if [ ! -d "$usr_share_ln/polkit-1/actions" ]; then
            mkdir -p "$usr_share_ln/polkit-1/actions"
        fi
        ln -s "$usr_share/polkit-1/actions/org.kylin.kaiming.policy" "$usr_share_ln/polkit-1/actions/org.kylin.kaiming.policy"
    fi

    # 安装 .mo 文件到指定的系统目录
    if [ ! -e "$usr_share_ln/locale/zh_CN/LC_MESSAGES/kaiming.mo" ]; then
        if [ ! -d "$usr_share_ln/locale/zh_CN/LC_MESSAGES" ]; then
            mkdir -p "$usr_share_ln/locale/zh_CN/LC_MESSAGES"
        fi
        ln -s "$usr_share/locale/zh_CN/LC_MESSAGES/kaiming.mo" "$usr_share_ln/locale/zh_CN/LC_MESSAGES/kaiming.mo" 
    fi

    if [ ! -e "${bin_ln_not_V11}/kaiming" ]; then
        ln -s "${bin_path}/kaiming" "${bin_ln_not_V11}/kaiming"
    fi

    if [ ! -e "${bin_ln_not_V11}/kaiming-system-dbus" ]; then
	    ln -s "${bin_path}/kaiming-system-dbus" "${bin_ln_not_V11}/kaiming-system-dbus"
    fi

    if [ ! -e "${bin_ln_not_V11}/kaiming-sessionproxy-dbus" ]; then
        ln -s "${bin_path}/kaiming-sessionproxy-dbus" "${bin_ln_not_V11}/kaiming-sessionproxy-dbus"
    fi

    if [ ! -e "${bin_ln_not_V11}/kaiming-systemproxy-dbus" ]; then
	    ln -s "${bin_path}/kaiming-systemproxy-dbus" "${bin_ln_not_V11}/kaiming-systemproxy-dbus"
    fi

else
    if [ ! -e "${bin_ln_V11}/kaiming" ]; then
        if [ ! -d "${bin_ln_V11}" ]; then
            mkdir -p "${bin_ln_V11}"
        fi
        ln -s "${bin_path}/kaiming" "${bin_ln_V11}/kaiming"
    fi
    if [ ! -e "${bin_ln_V11}/kaiming-system-dbus" ]; then
	    ln -s "${bin_path}/kaiming-system-dbus" "${bin_ln_V11}/kaiming-system-dbus"
    fi
    if [ ! -e "${bin_ln_V11}/kaiming-sessionproxy-dbus" ]; then
        ln -s "${bin_path}/kaiming-sessionproxy-dbus" "${bin_ln_V11}/kaiming-sessionproxy-dbus"
    fi
    if [ ! -e "${bin_ln_V11}/kaiming-systemproxy-dbus" ]; then
	    ln -s "${bin_path}/kaiming-systemproxy-dbus" "${bin_ln_V11}/kaiming-systemproxy-dbus"
    fi
fi
