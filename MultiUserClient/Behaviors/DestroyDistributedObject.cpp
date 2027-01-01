/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Destroy Distributed Object
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorDestroyDistributedObjectDecl();
CKERROR CreateDestroyDistributedObjectProto(CKBehaviorPrototype **pproto);
int DestroyDistributedObject(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorDestroyDistributedObjectDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Destroy Distributed Object");
    od->SetDescription("Destroys a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x68BC2BD6, 0x78650046));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateDestroyDistributedObjectProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateDestroyDistributedObjectProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Destroy Distributed Object");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Succeeded");
    proto->DeclareOutput("Failed");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(DestroyDistributedObject);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDINPUTPARAMS);

    *pproto = proto;
    return CK_OK;
}

int DestroyDistributedObject(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    CKBeObject *obj = (CKBeObject *)beh->GetInputParameterObject(1);
    CKBOOL success =
        obj && connection && connection->GetState() == MU_IN && connection->ObjectCommand(beh, MU_DESTROY, obj);
    beh->ActivateOutput(success ? 0 : 1);
    return CKBR_OK;
}
