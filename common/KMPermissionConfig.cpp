/*
 * Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
 *
 * kaiming is licensed under the GPL v2.0+.
 *
 * See the LICENSE file for more details.
 */

#include "KMFolder.h"

#include "KMLogger.h"
#include "KMPermissionConfig.h"
#include "KMUtil.h"

using namespace std;

class KMPermissionConfig::Private
{
public:
    string m_appId;
};

KMPermissionConfig::KMPermissionConfig(const string &id)
    : d_ptr(make_shared<Private>())
{
    d_ptr->m_appId = id;
}

KMPermissionConfig::~KMPermissionConfig()
{
}

bool KMPermissionConfig::loadFile(const std::string &metafile)
{
    if (!fs::exists(metafile))
    {
        KMInfo(metafile + " not exists");
        return false;
    }

    return true;
}

/**
 * @brief　加载配置文件
 */
bool KMPermissionConfig::loadConfiguration()
{
    string jsonFile = KMFolder::getHomePath() / ".config/kaiming-permission.json";
    if (!fs::exists(jsonFile))
    {
        return false;
    }

    m_root = KMJsonHelper::loadFile(jsonFile);
    if (!loadFile(jsonFile))
    {
        KMError("Failed to load the permission configuration file.");
        return false;
    }

    return true;
}


/**
 * @brief 解析配置文件
 */
AppPermissionConfig KMPermissionConfig::getPermissionConfig()
{
    if (!loadConfiguration())
    {
        return {};
    }

    AppPermissionConfig permissions;
    for (const auto& [appId, appPermissions] : m_root.items()) 
    {
        if (appId == d_ptr->m_appId)
        {
            KMJsonHelper perm(appPermissions);
            permissions.xdgUserDirs = perm.getBoolValue("xdg-user-dirs",false);
            permissions.filesystemDirs = perm.getBoolValue("filesystem-dirs",false);
            permissions.network = perm.getBoolValue("network",false);
            permissions.scanning = perm.getBoolValue("scanning",false);
            permissions.firewall = perm.getBoolValue("firewall",false);
            permissions.bluetooth = perm.getBoolValue("bluetooth",false);
            permissions.microphone = perm.getBoolValue("microphone",false);
            permissions.camera = perm.getBoolValue("camera",false);
            permissions.usb = perm.getBoolValue("usb",false);
            permissions.serial = perm.getBoolValue("serial",false);
            permissions.autostart = perm.getBoolValue("autostart",false);
            permissions.systemNotice = perm.getBoolValue("system_notice",false);
            permissions.systemTime = perm.getBoolValue("system_time",false);
            permissions.systemServer = perm.getBoolValue("system_server",false);
            permissions.modifySystemSettings = perm.getBoolValue("modify_system_settings",false);
            permissions.windowTop = perm.getBoolValue("window_top",false);
            permissions.preventsleep = perm.getBoolValue("prevent_sleep",false);
        }
        
    }

    return permissions;
}

/**
 * @brief 是否存在管控配置
 * @return true 成功，false 失败
 */
bool KMPermissionConfig::isExist()
{
   if (!loadConfiguration())
    {
        return false;
    }

    AppPermissionConfig config;
   
    if (m_root[d_ptr->m_appId].is_null())
    {
        return false;
    }

    return true;
}


