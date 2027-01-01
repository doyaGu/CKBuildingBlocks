/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                Get Incoming User
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetIncomingUserDecl();
CKERROR CreateGetIncomingUserProto(CKBehaviorPrototype **pproto);
int GetIncomingUser(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetIncomingUserDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Incoming User");
    od->SetDescription("Gets information about the user joining the current session.");
    od->SetCategory("Multiuser/User Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x00B82492, 0x615E2604));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetIncomingUserProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateGetIncomingUserProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Incoming User");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareInput("Stop");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Out");
    proto->DeclareOutput("Incoming");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("User ID", CKPGUID_INT);
    proto->DeclareOutParameter("User Name", CKPGUID_STRING);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetIncomingUser);

    *pproto = proto;
    return CK_OK;
}

int GetIncomingUser(const CKBehaviorContext &behcontext)
{
    return MUUserEvent(behcontext, MU_INCOMING);
}
