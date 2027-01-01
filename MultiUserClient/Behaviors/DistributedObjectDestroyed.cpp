/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//           Distributed Object Destroyed
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorDistributedObjectDestroyedDecl();
CKERROR CreateDistributedObjectDestroyedProto(CKBehaviorPrototype **pproto);
int DistributedObjectDestroyed(const CKBehaviorContext &behcontext);
CKERROR DistributedObjectDestroyedCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorDistributedObjectDestroyedDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Distributed Object Destroyed");
    od->SetDescription("Detects the destruction of a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x50132A5D, 0x7785008C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateDistributedObjectDestroyedProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateDistributedObjectDestroyedProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Distributed Object Destroyed");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");
    proto->DeclareOutput("Object");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Object", CKPGUID_BEOBJECT);
    proto->DeclareOutParameter("Distributed Object ID", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(DistributedObjectDestroyed);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDOUTPUTPARAMS);

    proto->SetBehaviorCallbackFct(DistributedObjectDestroyedCallBack);

    *pproto = proto;
    return CK_OK;
}

int DistributedObjectDestroyed(const CKBehaviorContext &behcontext)
{
    return MUObserve(behcontext, MU_DESTROYED);
}

CKERROR DistributedObjectDestroyedCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.CallbackMessage == CKM_BEHAVIORDETACH ||
        behcontext.CallbackMessage == CKM_BEHAVIORDEACTIVATESCRIPT)
    {
        MUConnection *connection = MUGetConnection(behcontext);
        if (connection)
            connection->Watch(behcontext.Behavior, MU_DESTROYED, FALSE);
    }
    return CK_OK;
}
