/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                 Get Session Time
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetSessionTimeDecl();
CKERROR CreateGetSessionTimeProto(CKBehaviorPrototype **pproto);
int GetSessionTime(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetSessionTimeDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Session Time");
    od->SetDescription("Returns the session time.");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x692306A2, 0x56160EEE));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetSessionTimeProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateGetSessionTimeProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Session Time");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Session Time", CKPGUID_MUTIME);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetSessionTime);

    *pproto = proto;
    return CK_OK;
}

int GetSessionTime(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    if (!connection || connection->GetState() != MU_IN)
        return CKBR_GENERICERROR;
    MultiuserTime time = connection->GetTime();
    beh->SetOutputParameterValue(0, &time);
    return CKBR_OK;
}
