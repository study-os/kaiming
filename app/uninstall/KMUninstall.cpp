/*
 * Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
 *
 * kaiming is licensed under the GPL v2.0+.
 * 
 * See the LICENSE file for more details.
 */

#include "KMUninstall.h"

#include <memory>

#include "common/KMError.h"
#include "common/KMFolder.h"
#include "common/KMLogger.h"
#include "common/KMOSTreeHandler.h"

REGISTER_SUBCOMMAND_DYNCREATE(uninstall, KMUninstall)

class KMUninstall::Options : public KMOption::Options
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
    bool m_bHelp;
    bool m_assumeYes;
    bool m_unusedYes;
    bool m_deleteDataYes;
    string m_arch;

    string m_sideload;
    string m_repoPath;
    vector<string> m_vecRefs;
};

void KMUninstall::Options::preParseHook()
{
    addOptions();
}

/**
 * @brief 命令行参数解析后操作
 */
void KMUninstall::Options::postParseHook()
{

    if (m_bHelp)
    {
        showUsage();
        exit(EXIT_SUCCESS);
    }
}

/**
 * @brief 命令行参数添加描述选项
 */
void KMUninstall::Options::addOptions()
{
    setDescription(_("\nUsage:\n \tkaiming uninstall [Options…] [quote…] - uninstalling package description\n"));

    //帮助选项
    addOption("help","h", KMOption::value<bool>(&m_bHelp)->defaultValue(false), _("display help options"));
    addOption("assumeyes", "y", KMOption::value<bool>(&m_assumeYes)->defaultValue(false), "automatic answer to all questions is yes");
    //应用选项
    addOption("delete-data", "", KMOption::value<bool>(&m_deleteDataYes)->defaultValue(false), "delete user data");
    addOption("unused", "", KMOption::value<bool>(&m_unusedYes)->defaultValue(false), "delete unused dependices");
    addOption("arch","",KMOption::value<std::string>(&m_arch),_("specify architecture"));
    
    //位置选项
    addPositionOption("REFS", KMOption::value<std::vector<std::string>>(&m_vecRefs),-1, _("specify the application REF"));
}

class KMUninstall::Private
{
public:
    shared_ptr<KMFolder> m_folder;
    map<string, KMRef> m_mapRefs;
    shared_ptr<KMOSTreeHandler> m_ostreeHandler;

    std::shared_ptr<Options> m_options;
    std::shared_ptr<KMPackageManager> m_packageManager;
};

KMUninstall::KMUninstall()
    : m_dPtr(make_shared<Private>())
{
    m_dPtr->m_folder = std::make_shared<KMFolder>(KMFolder());
    m_dPtr->m_ostreeHandler = std::make_shared<KMOSTreeHandler>(m_dPtr->m_folder->getRepoPath());
    m_dPtr->m_mapRefs = m_dPtr->m_ostreeHandler->getLocalRefs(BASE_REOMTE);
}

KMUninstall::~KMUninstall() = default;

int KMUninstall::dispose(int argc, char **argv)
{
    vector<string> vecUninstall;

    init();
    m_dPtr->m_options->parseCommandLine(argc, argv);
    
     if (m_dPtr->m_options->m_vecRefs.size() < 1)
    {
        kmlogger.error("Args error");
        return KM_ERROR_INVALID_ARGS;
    }

    for (const auto &ref : m_dPtr->m_options->m_vecRefs)
    {
        vecUninstall.emplace_back(ref);
    }

    return process(vecUninstall);
}

/// @brief 暂时只支持卸载 app，runtime 不支持卸载
/// @param vec_name 要卸载的 app
/// @return
int KMUninstall::process(const vector<string> &vectorAppIds)
{
    PackageManagerOptions pmOptions;
    pmOptions.assumeYes = m_dPtr->m_options->m_assumeYes;
    pmOptions.unusedYes = m_dPtr->m_options->m_unusedYes;
    pmOptions.deletedataYes = m_dPtr->m_options->m_deleteDataYes;
    pmOptions.arch = m_dPtr->m_options->m_arch;
    pmOptions.relativeRepoPath = m_dPtr->m_options->m_repoPath;

    int ret = m_dPtr->m_packageManager->processTask(TASK_TYPE_UNINSTALL, vectorAppIds, pmOptions);
    return ret;
}

void KMUninstall::init()
{
    m_dPtr->m_options = std::make_shared<Options>();
    m_dPtr->m_folder = std::make_shared<KMFolder>("/opt/kaiming", false);
    m_dPtr->m_packageManager = std::make_shared<KMPackageManager>();

}
