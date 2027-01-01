/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                   Lock Session
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorLockSessionDecl();
CKERROR CreateLockSessionProto(CKBehaviorPrototype **pproto);
int LockSession(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorLockSessionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Lock Session");
    od->SetDescription("Locks the current session; no more users can join (Session master only).");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x616377B3, 0x4B904D0C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateLockSessionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateLockSessionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Lock Session");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Locked");
    proto->DeclareOutput("Error");
    proto->DeclareOutput("Waiting For Answer");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Error", CKPGUID_MUERROR);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(LockSession);

    *pproto = proto;
    return CK_OK;
}

int LockSession(const CKBehaviorContext &behcontext)
{
    return MUSessionCommand(behcontext, MU_LOCK);
}
