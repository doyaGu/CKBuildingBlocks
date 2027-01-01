/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                  Set User Name
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorSetUserNameDecl();
CKERROR CreateSetUserNameProto(CKBehaviorPrototype **pproto);
int SetUserName(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorSetUserNameDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Set User Name");
    od->SetDescription("Sets the user name.");
    od->SetCategory("Multiuser/User Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x36194244, 0x75C95C4D));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateSetUserNameProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateSetUserNameProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set User Name");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("User Name", CKPGUID_STRING, "User");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(SetUserName);

    *pproto = proto;
    return CK_OK;
}

int SetUserName(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    if (!connection)
        return CKBR_GENERICERROR;
    const char *name = (const char *)beh->GetInputParameterReadDataPtr(1);
    if (name)
        connection->SetUserName(name);
    return CKBR_OK;
}
