#include "CKAll.h"

#include "CKMultiuserManager.h"

#ifdef CK_LIB
#define InitInstance _MultiUserClient_InitInstance
#define ExitInstance _MultiUserClient_ExitInstance
#define RegisterBehaviorDeclarations Register_MultiUserClient_BehaviorDeclarations
#define CKGetPluginInfoCount CKGet_MultiUserClient_PluginInfoCount
#define CKGetPluginInfo CKGet_MultiUserClient_PluginInfo
#define g_PluginInfo g_MultiUserClient_PluginInfo
#endif

CKERROR InitInstance(CKContext *context)
{
    new CKMultiuserManager(context);
    return CK_OK;
}

CKERROR ExitInstance(CKContext *context)
{
    CKMultiuserManager *manager = CKMultiuserManager::GetManager(context);
    if (manager)
    {
        CKParameterManager *pm = context->GetParameterManager();
        pm->UnRegisterParameterType(CKPGUID_MUCLASS);
        pm->UnRegisterParameterType(CKPGUID_MUSTATE);
        delete manager;
    }
    return CK_OK;
}

CKPluginInfo g_PluginInfo[3];

PLUGIN_EXPORT int CKGetPluginInfoCount()
{
    return 3;
}

PLUGIN_EXPORT CKPluginInfo *CKGetPluginInfo(int Index)
{
    if (Index < 0 || Index >= 3)
        return NULL;
    g_PluginInfo[0].m_Author = "Virtools";
    g_PluginInfo[0].m_Description = "Multiuser Building Blocks for Virtools Server";
    g_PluginInfo[0].m_Extension = "";
    g_PluginInfo[0].m_Type = CKPLUGIN_BEHAVIOR_DLL;
    g_PluginInfo[0].m_Version = 0x000001;
    g_PluginInfo[0].m_InitInstanceFct = MURegisterTypes;
    g_PluginInfo[0].m_ExitInstanceFct = MUReleaseTypes;
    g_PluginInfo[0].m_GUID = CKGUID(0x63FD36F5, 0x0B410E9E);
    g_PluginInfo[0].m_Summary = "Virtools Multiuser";

    g_PluginInfo[1].m_Author = "Virtools";
    g_PluginInfo[1].m_Description = "Multiuser Manager for Virtools Server";
    g_PluginInfo[1].m_Extension = "";
    g_PluginInfo[1].m_Type = CKPLUGIN_MANAGER_DLL;
    g_PluginInfo[1].m_Version = 0x000001;
    g_PluginInfo[1].m_InitInstanceFct = InitInstance;
    g_PluginInfo[1].m_ExitInstanceFct = ExitInstance;
    g_PluginInfo[1].m_GUID = MULTIUSER_MANAGER_GUID;
    g_PluginInfo[1].m_Summary = "Virtools Multiuser";

    g_PluginInfo[2].m_Author = "Virtools";
    g_PluginInfo[2].m_Description = "Multiuser Interface for Virtools Server";
    g_PluginInfo[2].m_Extension = "";
    g_PluginInfo[2].m_Type = CKPLUGIN_EXTENSION_DLL;
    g_PluginInfo[2].m_Version = 0x000001;
    g_PluginInfo[2].m_InitInstanceFct = NULL;
    g_PluginInfo[2].m_ExitInstanceFct = NULL;
    g_PluginInfo[2].m_GUID = CKGUID(0x49353A99, 0x4DF0774D);
    g_PluginInfo[2].m_Summary = "Multiuser Interface";

    return &g_PluginInfo[Index];
}

PLUGIN_EXPORT void RegisterBehaviorDeclarations(XObjectDeclarationArray *reg);

void RegisterBehaviorDeclarations(XObjectDeclarationArray *reg)
{
    RegisterBehavior(reg, FillBehaviorCreateSessionDecl);
    RegisterBehavior(reg, FillBehaviorJoinSessionDecl);
    RegisterBehavior(reg, FillBehaviorLeaveSessionDecl);
    RegisterBehavior(reg, FillBehaviorGetSessionStateDecl);
    RegisterBehavior(reg, FillBehaviorGetSessionsListDecl);
    RegisterBehavior(reg, FillBehaviorSetUserNameDecl);
    RegisterBehavior(reg, FillBehaviorLockSessionDecl);
    RegisterBehavior(reg, FillBehaviorUnlockSessionDecl);
    RegisterBehavior(reg, FillBehaviorRemoveUserDecl);
    RegisterBehavior(reg, FillBehaviorGetIncomingUserDecl);
    RegisterBehavior(reg, FillBehaviorGetOutgoingUserDecl);
    RegisterBehavior(reg, FillBehaviorUserNameModifiedDecl);
    RegisterBehavior(reg, FillBehaviorNetworkSendMessageDecl);
    RegisterBehavior(reg, FillBehaviorNetworkSendMessageToListDecl);
    RegisterBehavior(reg, FillBehaviorNetworkSendArrayMessageDecl);
    RegisterBehavior(reg, FillBehaviorNetworkSendArrayMessageToListDecl);
    RegisterBehavior(reg, FillBehaviorNetworkWaitMessageDecl);
    RegisterBehavior(reg, FillBehaviorNetworkWaitArrayMessageDecl);
    RegisterBehavior(reg, FillBehaviorGetSessionTimeDecl);
    RegisterBehavior(reg, FillBehaviorManageDistributedClassesDecl);
    RegisterBehavior(reg, FillBehaviorDistributedObjectCreatedDecl);
    RegisterBehavior(reg, FillBehaviorCreateDistributedObjectDecl);
    RegisterBehavior(reg, FillBehaviorGetUserPropertiesDecl);
    RegisterBehavior(reg, FillBehaviorSetUserPropertiesDecl);
    RegisterBehavior(reg, FillBehaviorBindDistributedObjectDecl);
    RegisterBehavior(reg, FillBehaviorControlDistributedObjectDecl);
    RegisterBehavior(reg, FillBehaviorReleaseDistributedObjectDecl);
    RegisterBehavior(reg, FillBehaviorDestroyDistributedObjectDecl);
    RegisterBehavior(reg, FillBehaviorDistributedObjectDestroyedDecl);
    RegisterBehavior(reg, FillBehaviorUserPropertyModifiedDecl);
    RegisterBehavior(reg, FillBehaviorSetPredictionDecl);
    RegisterBehavior(reg, FillBehaviorGetCurrentOwnerDecl);
    RegisterBehavior(reg, FillBehaviorOwnerChangedDecl);
    RegisterBehavior(reg, FillBehaviorSetPredictionPeriodDecl);
}
