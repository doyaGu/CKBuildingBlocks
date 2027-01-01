/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                  Owner Changed
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorOwnerChangedDecl();
CKERROR CreateOwnerChangedProto(CKBehaviorPrototype **pproto);
int OwnerChanged(const CKBehaviorContext &behcontext);
CKERROR OwnerChangedCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorOwnerChangedDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Owner Changed");
    od->SetDescription("Detects change of owner");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x2E8C0774, 0x18C54A2C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateOwnerChangedProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateOwnerChangedProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Owner Changed");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");
    proto->DeclareOutput("New Owner");
    proto->DeclareOutput("Object Released");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->DeclareOutParameter("Owner ID", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(OwnerChanged);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDOUTPUTPARAMS);

    proto->SetBehaviorCallbackFct(OwnerChangedCallBack);

    *pproto = proto;
    return CK_OK;
}

int OwnerChanged(const CKBehaviorContext &behcontext)
{
    return MUObserve(behcontext, MU_OWNER);
}

CKERROR OwnerChangedCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.CallbackMessage == CKM_BEHAVIORDETACH ||
        behcontext.CallbackMessage == CKM_BEHAVIORDEACTIVATESCRIPT)
    {
        MUConnection *connection = MUGetConnection(behcontext);
        if (connection)
            connection->Watch(behcontext.Behavior, MU_OWNER, FALSE);
    }
    return CK_OK;
}
