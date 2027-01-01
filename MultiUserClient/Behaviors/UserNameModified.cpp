/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                User Name Modified
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorUserNameModifiedDecl();
CKERROR CreateUserNameModifiedProto(CKBehaviorPrototype **pproto);
int UserNameModified(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorUserNameModifiedDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("User Name Modified");
    od->SetDescription("Detects when the name of a user changes.");
    od->SetCategory("Multiuser/User Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x082C43CC, 0x746721A3));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateUserNameModifiedProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateUserNameModifiedProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("User Name Modified");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareInput("Stop");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Out");
    proto->DeclareOutput("User");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("User ID", CKPGUID_INT);
    proto->DeclareOutParameter("User Name", CKPGUID_STRING);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(UserNameModified);

    *pproto = proto;
    return CK_OK;
}

int UserNameModified(const CKBehaviorContext &behcontext)
{
    return MUUserEvent(behcontext, MU_RENAMED);
}
