/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Release Distributed Object
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorReleaseDistributedObjectDecl();
CKERROR CreateReleaseDistributedObjectProto(CKBehaviorPrototype **pproto);
int ReleaseDistributedObject(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorReleaseDistributedObjectDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Release Distributed Object");
    od->SetDescription("Drops a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x4EA237EB, 0x53D7674A));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateReleaseDistributedObjectProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateReleaseDistributedObjectProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Release Distributed Object");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Succeeded");
    proto->DeclareOutput("Failed");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(ReleaseDistributedObject);

    *pproto = proto;
    return CK_OK;
}

int ReleaseDistributedObject(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    CKBeObject *obj = (CKBeObject *)beh->GetInputParameterObject(1);
    CKBOOL success =
        obj && connection && connection->GetState() == MU_IN && connection->ObjectCommand(beh, MU_RELEASE, obj);
    beh->ActivateOutput(success ? 0 : 1);
    return CKBR_OK;
}
