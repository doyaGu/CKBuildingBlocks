/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                Get Session State
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetSessionStateDecl();
CKERROR CreateGetSessionStateProto(CKBehaviorPrototype **pproto);
int GetSessionState(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetSessionStateDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Session State");
    od->SetDescription("Returns the state of the current session.");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x0CD44E52, 0x639167C1));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetSessionStateProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateGetSessionStateProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Session State");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");
    proto->DeclareOutput("Session Closed");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Removed ?", CKPGUID_BOOL);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetSessionState);

    *pproto = proto;
    return CK_OK;
}

int GetSessionState(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    if (!connection)
        return MUFail(beh, 2);
    if (beh->IsInputActive(1))
    {
        beh->ActivateInput(1, FALSE);
        beh->ActivateOutput(1);
        return CKBR_OK;
    }
    if (beh->IsInputActive(0))
    {
        beh->ActivateInput(0, FALSE);
        beh->ActivateOutput(0);
    }
    if (connection->GetState() != MU_OUT)
        return CKBR_ACTIVATENEXTFRAME;
    CKBOOL removed = connection->WasRemoved();
    beh->SetOutputParameterValue(0, &removed);
    beh->ActivateOutput(2);
    return CKBR_OK;
}
