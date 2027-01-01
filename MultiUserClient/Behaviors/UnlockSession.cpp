/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                  Unlock Session
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorUnlockSessionDecl();
CKERROR CreateUnlockSessionProto(CKBehaviorPrototype **pproto);
int UnlockSession(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorUnlockSessionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Unlock Session");
    od->SetDescription("Unlocks the current session (Session master only).");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x32FE02F6, 0x03327E7C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateUnlockSessionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateUnlockSessionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Unlock Session");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("UnLocked");
    proto->DeclareOutput("Error");
    proto->DeclareOutput("Waiting For Answer");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Error", CKPGUID_MUERROR);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(UnlockSession);

    *pproto = proto;
    return CK_OK;
}

int UnlockSession(const CKBehaviorContext &behcontext)
{
    return MUSessionCommand(behcontext, MU_UNLOCK);
}
