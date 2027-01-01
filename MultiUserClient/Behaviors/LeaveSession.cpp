/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                  Leave Session
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorLeaveSessionDecl();
CKERROR CreateLeaveSessionProto(CKBehaviorPrototype **pproto);
int LeaveSession(const CKBehaviorContext &behcontext);
CKERROR LeaveSessionCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorLeaveSessionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Leave Session");
    od->SetDescription("Removes the user (client) from the current session.");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x65EC721A, 0x5EDA2A8C));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateLeaveSessionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateLeaveSessionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Leave Session");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Left");
    proto->DeclareOutput("Error");
    proto->DeclareOutput("Waiting For Answer");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Error", CKPGUID_MUERROR);

    proto->DeclareLocalParameter("", CKPGUID_INT);

    proto->DeclareSetting("Wait Confirmation", CKPGUID_BOOL, "TRUE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(LeaveSession);

    proto->SetBehaviorCallbackFct(LeaveSessionCallBack);

    *pproto = proto;
    return CK_OK;
}

int LeaveSession(const CKBehaviorContext &behcontext)
{
    return MUSessionCommand(behcontext, MU_LEAVE);
}

CKERROR LeaveSessionCallBack(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    if (behcontext.CallbackMessage == CKM_BEHAVIORSETTINGSEDITED)
    {
        CKBOOL wait = TRUE;
        beh->GetLocalParameterValue(1, &wait);
        if (wait && beh->GetOutputCount() < 3)
            beh->AddOutput("Waiting");
        if (!wait && beh->GetOutputCount() == 3)
            beh->DeleteOutput(2);
    }
    return CK_OK;
}
