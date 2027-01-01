/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Manage Distributed Classes
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorManageDistributedClassesDecl();
CKERROR CreateManageDistributedClassesProto(CKBehaviorPrototype **pproto);
CKERROR ManageDistributedClassesCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorManageDistributedClassesDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Manage Distributed Classes");
    od->SetDescription("Creates and configures distributed classes.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x245C482D, 0x4FF6678C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateManageDistributedClassesProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateManageDistributedClassesProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Manage Distributed Classes");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);

    proto->SetBehaviorFlags(CKBEHAVIOR_CUSTOMEDITDIALOG);

    proto->SetBehaviorCallbackFct(ManageDistributedClassesCallBack);

    *pproto = proto;
    return CK_OK;
}

CKERROR ManageDistributedClassesCallBack(const CKBehaviorContext &behcontext)
{
    if (!behcontext.Behavior || behcontext.CallbackMessage != CKM_BEHAVIOREDITED)
        return CK_OK;
    CKMultiuserManager *manager = CKMultiuserManager::GetManager(behcontext.Context);
    if (!manager || !behcontext.Context->GetParameterManager())
        return CKBR_GENERICERROR;
    if (manager->m_ClassEditor)
        return manager->m_ClassEditor(manager, behcontext.Behavior);
    return CK_OK;
}
