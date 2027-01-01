/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                Get Current Owner
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetCurrentOwnerDecl();
CKERROR CreateGetCurrentOwnerProto(CKBehaviorPrototype **pproto);
int GetCurrentOwner(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetCurrentOwnerDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Current Owner");
    od->SetDescription("Tests if the distributed object has an owner.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x2D25018B, 0x53054B6C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetCurrentOwnerProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateGetCurrentOwnerProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Current Owner");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Self");
    proto->DeclareOutput("Other");
    proto->DeclareOutput("None");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->DeclareOutParameter("Owner ID", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetCurrentOwner);

    *pproto = proto;
    return CK_OK;
}

int GetCurrentOwner(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    CKBeObject *obj = (CKBeObject *)beh->GetInputParameterObject(1);
    if (!connection || connection->GetState() != MU_IN || !obj)
    {
        beh->ActivateOutput(2);
        return CKBR_OK;
    }
    CKBOOL self = FALSE;
    int id = (unsigned short)connection->GetOwner(obj, self);
    beh->SetOutputParameterValue(0, &id);
    beh->ActivateOutput(!id ? 2 : self ? 0 : 1);
    return CKBR_OK;
}
