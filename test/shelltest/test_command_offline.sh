#
# Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
#
# kaiming is licensed under the GPL v2.0+.
#
# See the LICENSE file for more details.
#

#!/bin/bash
failed_scripts=()
run_script() {
    local script_name=$1
    echo $1
    shift
    chmod +x $script_name
    ./$script_name $@
    # echo $?
    if [ $? -ne 0 ]; then
        failed_scripts+=($script_name)
    fi
}

get_app_info() {
    local target_app="$1"

    local kaiming_list=$(kaiming list | tail -n +2)

    local matched=$(echo "$kaiming_list" | awk -v app="$target_app" '$1 == app')

    if [ -n "$matched" ]; then
        channel=$(kaiming info $target_app| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "分支" | head -n 1 | awk '{print $2}')
        module=$(kaiming info $target_app| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "模块" | head -n 1 | awk '{print $2}')
        version=$(kaiming info $target_app| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "版本" | head -n 1 | awk '{print $2}')

        return 0
    else
        first_app=$(echo "$kaiming_list" | awk '$1 != "top.openkylin.base" && $1 != "top.openkylin.ukui" {print; exit}')

        if [ -n "$first_app" ]; then
            app=$(echo "$first_app" | awk '{print $1}')
            app_name=$(kaiming info $app| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "标识" | head -n 1 | awk '{print $2}')
            channel=$(kaiming info $app| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "分支" | head -n 1 | awk '{print $2}')
            module=$(kaiming info $app| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "模块" | head -n 1 | awk '{print $2}')
            version=$(kaiming info $tapp| sed 's/\x1B\[[0-9;]*[mGK]//g' | grep -i "版本" | head -n 1 | awk '{print $2}')

            return 0
        else
            echo "未找到任何可用的应用"
            return 1
        fi
    fi
}


run_test_case() { 

    hostname=$(whoami)
    filename=$(basename "$1" | tr -d '\0') # 提取文件名
    app_id=$(echo "$filename" | sed 's/\(-x86_64.*\)//')
    echo $app_id


    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------1 check_install_id--------------------------------"
    run_script check_install_id.sh $app_name 
    echo "-------------------------------end--------------------------------"

    get_app_info $app_id

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------2 check_run--------------------------------"
    run_script check_run.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------3 check_run_id--------------------------------"
    run_script check_run_id.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------4 check_run_id_version--------------------------------"
    run_script check_run_id_version.sh $app_id $version 
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------5 check_run_id_version_module--------------------------------"
    run_script check_run_id_version_module.sh $app_id $version $module
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------6 check_run_id_version_module_channel--------------------------------"
    run_script check_run_id_version_module_channel.sh $app_id $version $module $channel
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------7 check_run_devel--------------------------------"
    run_script check_run_devel.sh $app_id -d
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------8 check_run_command--------------------------------"
    run_script check_run_command.sh $app_id  env
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------9 check_run_at-spi--------------------------------"
    run_script check_run_at-spi.sh $app_id 
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------10 check_run_f1--------------------------------"
    run_script check_run_f1.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------11 check_run_hostname--------------------------------"
    run_script check_run_hostname.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------12 check_run_infojson--------------------------------"
    run_script check_run_infojson.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------13 check_run_ps--------------------------------"
    run_script check_run_ps.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------14 check_run_timezone--------------------------------"
    run_script check_run_timezone.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------15 check_run_U--------------------------------"
    run_script check_run_U.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------16 check_run_Udir--------------------------------"
    run_script check_run_Udir.sh $app_id  
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------17 check_run_game--------------------------------"
    run_script check_run_game.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------18 check_ps--------------------------------"
    run_script check_ps.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------19 check_enter--------------------------------"
    run_script check_enter.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------20 check_enter_pid--------------------------------"
    run_script check_enter_pid.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------21 check_enter_containerid--------------------------------"
    run_script check_enter_containerid.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------22 check_enter_command-------------------------------"
    run_script check_enter_command.sh $app_id env
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------23 check_enter_appid--------------------------------"
    run_script check_enter_appid.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------24 check_kill-------------------------------"
    run_script check_kill.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------25 check_kill_pid-------------------------------"
    run_script check_kill_pid.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------26 check_kill_containerid-------------------------------"
    run_script check_kill_containerid.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------27 check_kill_appid--------------------------------"
    run_script check_kill_appid.sh $app_id
    echo "-------------------------------end--------------------------------"


    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------28 check_uninstall--------------------------------"
    run_script check_uninstall.sh $app_id 
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------29 check_install_id--------------------------------"
    run_script check_install_id.sh $app_name
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------30 check_uninstall--------------------------------"
    run_script check_uninstall.sh $app_id 
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------31 check_install_id--------------------------------"
    run_script check_install_id.sh $app_name
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------32 check_uninstall_delete-data--------------------------------"
    run_script check_uninstall_delete-data.sh  $app_id
    echo "-------------------------------end--------------------------------"
    echo

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------33 check_install_id--------------------------------"
    run_script check_install_id.sh $app_name
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------34 check_list--------------------------------"
    run_script check_list.sh
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------35 check_list_kind--------------------------------"
    run_script check_list_kind.sh app
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------36 check_list_module.sh--------------------------------"
    run_script check_list_module.sh $module
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------37 check_info--------------------------------"
    run_script check_info.sh $app_id
    echo "-------------------------------end--------------------------------"
    
    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------38 check_info_L--------------------------------"
    run_script check_info_L.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------39 check_info_listfiles.sh--------------------------------"
    run_script check_info_listfiles.sh  $app_id -L
    echo "-------------------------------end--------------------------------"


    base_dir="/opt/kaiming/share/applications/"  # 替换为你需要搜索的路径
    match_desktop=$(find "$base_dir" -type f -name "*.desktop" -exec grep -l "$app_id" {} \;)
    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------40 check_which-------------------------------"
    run_script check_which.sh $match_desktop
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------41 check_remotemodify--------------------------------"
    run_script check_remotemodify.sh https://archive2.kylinos.cn/KM/repo-v11
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------42 check_changelog--------------------------------"
    run_script check_changelog.sh $app_id
    echo "-------------------------------end--------------------------------"


    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------43 check_install_compatibility--------------------------------"
    run_script check_install_compatibility.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------44 check_install_devel--------------------------------"
    run_script check_install_devel.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------45 check_install_f--------------------------------"
    run_script check_install_f.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------46 check_install_higher_or_lower_version_runtime--------------------------------"
    run_script check_install_higher_or_lower_version_runtime.sh $app_id $version
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------47 check_install_newversionofapp--------------------------------"
    run_script check_install_newversionofapp.sh $app_id $version
    echo "-------------------------------end--------------------------------"    

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------48 check_install_ok--------------------------------"
    run_script check_install_ok.sh $app_id
    echo "-------------------------------end--------------------------------"


    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------49 check_print-meta--------------------------------"
    run_script check_print-meta.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------50 check_run_id--------------------------------"
    run_script check_run_id.sh $app_id
    echo "-------------------------------end--------------------------------"
    sleep 10

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------51 check_validversion--------------------------------"
    run_script check_validversion.sh $app_id
    echo "-------------------------------end--------------------------------"

    echo
    echo "-------------------------------start--------------------------------"
    echo "-------------------------------52 check_uninstall--------------------------------"
    run_script check_uninstall.sh $app_id 
    echo "-------------------------------end--------------------------------"

    if [ ${#failed_scripts[@]} -ne 0 ]; then
        echo "以下脚本执行失败: $app_id：${failed_scripts[@]}" >> /home/$hostname/failed_ids.txt
    fi
}

arch=$(uname -m)
if [ -z "$1" ];then
    app_path=$(pwd)
else
    app_path="$1"
fi
echo $app_path
file=("$app_path"/*ok)
if [ ! -e "${file[0]}" ];then
    echo "无离线包"
    exit 1
fi 
for app_name in "$app_path"/*.ok; do
    echo "正在处理 $app_name"
    sleep 2
    failed_scripts=()
    run_test_case $app_name 
done


