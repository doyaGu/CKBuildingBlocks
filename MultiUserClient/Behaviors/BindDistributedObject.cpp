/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//             Bind Distributed Object
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorBindDistributedObjectDecl();
CKERROR CreateBindDistributedObjectProto(CKBehaviorPrototype **pproto);
int BindDistributedObject(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorBindDistributedObjectDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Bind Distributed Object");
    od->SetDescription("Binds a distributed object to a BeObject.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x0B8B11A8, 0x081A32E0));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateBindDistributedObjectProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateBindDistributedObjectProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Bind Distributed Object");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Succeeded");
    proto->DeclareOutput("Failed");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Distributed Object ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(BindDistributedObject);

    *pproto = proto;
    return CK_OK;
}

int BindDistributedObject(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    CKBeObject *obj = (CKBeObject *)beh->GetInputParameterObject(2);
    CKBOOL success =
        obj && connection && connection->GetState() == MU_IN && connection->ObjectCommand(beh, MU_BIND, obj);
    beh->ActivateOutput(success ? 0 : 1);
    return CKBR_OK;
}
