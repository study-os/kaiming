#
# Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
#
# kaiming is licensed under the GPL v2.0+.
#
# See the LICENSE file for more details.
#

#!/bin/bash

if [ $# -ne 2 ]; then
    echo "请提供应用名称+env(指定command=env)作为参数"
    exit 0
fi
target=$1
command=$2

if [ $command != "env" ]; then
    echo "请提供env作为参数"
    exit 0
fi

function is_app_running() {
    local target="$1"
    # 只匹配第一列（appid）
    kaiming ps | tail -n +2 | awk '{print $1}' | grep -q "^$target$"
}

if is_app_running "$target"; then
    echo "应用'$target'已经运行,请重新输入其他应用名称" 
    exit 0
fi

kaiming run --command=$command "$target"
sleep 20
container_env=$(kaiming run --command=$command "$target"  2>/dev/null)

if echo "$container_env" | grep  -q "APP_VERSION"; then
    echo "command命令执行成功"
else
    echo "command命令执行失败"
    exit 1
fi

