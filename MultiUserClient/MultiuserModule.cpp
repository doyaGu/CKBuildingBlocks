#include "CKAll.h"

#include "CKMultiuserManager.h"
#ifdef CKBB_VSMANAGER2
#include "MultiuserConnection.h"

class MultiuserModule : public VSMModule2
{
public:
    explicit MultiuserModule(CKContext *context) : m_Context(context) {}

    virtual CKGUID GetGuid() const { return CKGUID(0x3D6445EB, 0x15AD5B78); }
    virtual const char *GetName() const { return "Virtools Client Multiuser Module"; }
    virtual unsigned GetVersion() const { return 0x00010000; }

    virtual VSMModuleConnection2 *Open(VSMConnection2 &link, uint8_t number)
    {
        CKMultiuserManager *manager = CKMultiuserManager::GetManager(m_Context);
        return manager ? new MultiuserConnection(m_Context, *manager, link, number) : NULL;
    }

private:
    CKContext *m_Context;
};
#endif

CKDWORD CKMultiuserManager::GetValidFunctionsMask()
{
    return CKMANAGER_FUNC_OnCKInit | CKMANAGER_FUNC_OnCKEnd;
}

CKERROR CKMultiuserManager::OnCKInit()
{
#ifdef CKBB_VSMANAGER2
    VSManager2 *manager = (VSManager2 *)m_Context->GetManagerByGuid(VSMANAGER_GUID);
    if (manager && !m_Module)
    {
        m_Module = new MultiuserModule(m_Context);
        manager->RegisterModule(m_Module);
    }
#endif
    return CK_OK;
}

CKERROR CKMultiuserManager::OnCKEnd()
{
#ifdef CKBB_VSMANAGER2
    if (m_Module)
    {
        VSManager2 *manager = (VSManager2 *)m_Context->GetManagerByGuid(VSMANAGER_GUID);
        if (manager)
            manager->UnregisterModule(m_Module);
        delete m_Module;
        m_Module = NULL;
    }
#endif
    return CK_OK;
}
