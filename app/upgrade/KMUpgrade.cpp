/*
 * Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
 *
 * kaiming is licensed under the GPL v2.0+.
 * 
 * See the LICENSE file for more details.
 */

#include "KMUpgrade.h"

#include <fcntl.h>
#include <sys/personality.h>
#include <grp.h>
#include <pwd.h>
#include <nlohmann/json.hpp>
#include <sstream>

#include "app/list/KMList.h"
#include "app/search/KMSearch.h"
#include "common/KMPackageManager.h"
#include "common/KMError.h"
#include "common/KMLogger.h"
#include "common/KMUtil.h"
#include "common/KMStringUtils.h"
#include "common/KMDbusJson.h"

/**
 * @brief 更新子命令的参数解析
 */
class KMUpgrade::Options : public KMOption::Options
{
public:
    Options() = default;
    ~Options() override = default;

protected:
    /**
     * @brief 命令行参数解析后操作
     */
    void preParseHook() override;

    /**
     * @brief 命令行参数解析后操作
     */
    void postParseHook() override;

private:
    /**
     * @brief 命令行参数添加描述选项
     */
    void addOptions();

public:
    bool m_help;
    bool m_assumeYes;
    string m_arch;
};

void KMUpgrade::Options::preParseHook()
{
    addOptions();
}

/**
 * @brief 命令行参数解析后操作
 */
void KMUpgrade::Options::postParseHook()
{
    if (m_help)
    {
        showUsage();
        exit(EXIT_SUCCESS);
    }
}

/**
 * @brief 命令行参数添加描述选项
 */
void KMUpgrade::Options::addOptions()
{
    setDescription(_("\nUsage:\n \tkaiming upgrade - upgrade all packages\n"));
    //帮助选项
    addOption("help","h", KMOption::value<bool>(&m_help)->defaultValue(false), _("display Help Options"));
    addOption("assumeyes", "y", KMOption::value<bool>(&m_assumeYes)->defaultValue(false), _("automatic answer to all questions is yes"));
}

class KMUpgrade::Private
{
public:
    std::shared_ptr<Options> m_options;
    std::shared_ptr<KMFolder> m_folder;
    std::shared_ptr<KMUtil> m_util;
    std::shared_ptr<KMEnv> m_env;
    std::shared_ptr<KMOSTreeHandler> m_ostreeHandler;
    std::shared_ptr<KMPackageManager> m_packageManager;
    std::shared_ptr<KMList> m_list;
    std::shared_ptr<KMSearch> m_search;

    bool m_isYes = false;
    std::string m_arch;

    map<string, string> m_localRefs; // 本地安装的软件包列表
};

REGISTER_SUBCOMMAND_DYNCREATE(upgrade, KMUpgrade)

KMUpgrade::KMUpgrade()
    : d(std::make_unique<Private>())
{
    init();
}

KMUpgrade::~KMUpgrade() = default;

int KMUpgrade::dispose(int argc, char **argv)
{   
    vector<string> vecUpgrade;
    for (int i = 1; i < argc; i++)
    {
        if (argv[i][0] != '-')
        {
            vecUpgrade.emplace_back(argv[i]);
        }
        else if (!vecUpgrade.empty())
        {
            kmlogger.error("args error");
            return KM_ERROR_INVALID_ARGS;
        }
    }

    init();

    // 参数解析
    d->m_options->parseCommandLine(argc, argv);
    int ret = start(vecUpgrade);
    return ret;
}

/**
 * @brief 开始对已获取的用户软件包列表执行安装
 *
 * @param vecName
 * @return int
 */
int KMUpgrade::start(const vector<string> &vecName)
{
    PackageManagerOptions pmOptions;
    pmOptions.assumeYes = d->m_options->m_assumeYes;
    pmOptions.arch = d->m_options->m_arch;
    pmOptions.force = true;
    std::vector filterIds = filterIdsNotInRemote(pmOptions);

    int ret = d->m_packageManager->processTask(TASK_TYPE_UPGRADE, filterIds, pmOptions);

    return ret;
}

void KMUpgrade::init()
{
    d->m_options = std::make_shared<Options>();
    d->m_folder = std::make_shared<KMFolder>("/opt/kaiming", false);
    d->m_util = std::make_shared<KMUtil>();
    d->m_env = std::make_shared<KMEnv>();
    fs::path repoPath = d->m_folder->getRepoPath();
    d->m_ostreeHandler = std::make_shared<KMOSTreeHandler>(d->m_folder->getRepoPath());
    d->m_packageManager = std::make_shared<KMPackageManager>();
    d->m_list = std::make_shared<KMList>();
    d->m_search = std::make_shared<KMSearch>();
    d->m_localRefs = d->m_ostreeHandler->getLocalRefsDeployedMap(REPO_NAME);
}

std::vector<std::string> KMUpgrade::filterIdsNotInRemote(PackageManagerOptions pmOptions)
{
    std::map<std::string, std::string> localAppsInfo = d->m_list->getLocalAppIds(false);
    vector<string> vectorIds;
    std::streambuf* oldCoutBuffer = nullptr;
    std::ostringstream dummyStream;

    // 开始拦截输出
    oldCoutBuffer = std::cout.rdbuf();
    std::cout.rdbuf(dummyStream.rdbuf());
    for (const auto& ids : localAppsInfo) 
    {
        // int errorCode = 0;
        string completePath = d->m_packageManager->searchInfo(ids.first, pmOptions);
        // 按 '/' 分割字符串
        std::vector<std::string> splitPath;
        std::istringstream iss(completePath);
        std::string token;
        while (std::getline(iss, token, '/')) 
        {
            if (!token.empty()) 
            {
                splitPath.push_back(token);
            }
        }

        // 提取 id 和 version
        std::string remoteId, remoteVersion;
        if (splitPath.size() >= 5) 
        {
            remoteId = splitPath[3];
            remoteVersion = splitPath[5];
        }
        if (!remoteId.empty() && ids.second != remoteVersion) 
        {
            vectorIds.push_back(remoteId);
        }
    }
    // 恢复输出
    std::cout.rdbuf(oldCoutBuffer);
    return vectorIds;
}
