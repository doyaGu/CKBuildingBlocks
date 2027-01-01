/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                   Remove User
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorRemoveUserDecl();
CKERROR CreateRemoveUserProto(CKBehaviorPrototype **pproto);
int RemoveUser(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorRemoveUserDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Remove User");
    od->SetDescription("Removes a user from the current session (Session master only).");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x2BB8314E, 0x4EA3163B));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateRemoveUserProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateRemoveUserProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Remove User");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("User ID", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(RemoveUser);

    *pproto = proto;
    return CK_OK;
}

int RemoveUser(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    if (!connection)
        return CKBR_GENERICERROR;
    int user = 0;
    beh->GetInputParameterValue(1, &user);
    connection->RemoveUser(user);
    return CKBR_OK;
}
