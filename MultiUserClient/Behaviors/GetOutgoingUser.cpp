/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                Get Outgoing User
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetOutgoingUserDecl();
CKERROR CreateGetOutgoingUserProto(CKBehaviorPrototype **pproto);
int GetOutgoingUser(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetOutgoingUserDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Outgoing User");
    od->SetDescription("Gets information about the user leaving the current session.");
    od->SetCategory("Multiuser/User Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x589A6446, 0x44DA70A6));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetOutgoingUserProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateGetOutgoingUserProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Outgoing User");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareInput("Stop");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Out");
    proto->DeclareOutput("Outgoing");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("User ID", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetOutgoingUser);

    *pproto = proto;
    return CK_OK;
}

int GetOutgoingUser(const CKBehaviorContext &behcontext)
{
    return MUUserEvent(behcontext, MU_OUTGOING);
}
