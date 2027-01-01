/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                   Join Session
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorJoinSessionDecl();
CKERROR CreateJoinSessionProto(CKBehaviorPrototype **pproto);
int JoinSession(const CKBehaviorContext &behcontext);
CKERROR JoinSessionCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorJoinSessionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Join Session");
    od->SetDescription("Adds the user (client) to a session.");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x3D3B500C, 0x0A9605EA));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateJoinSessionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateJoinSessionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Join Session");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Joined");
    proto->DeclareOutput("Waiting For Answer");
    proto->DeclareOutput("Error");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Session ID", CKPGUID_INT);
    proto->DeclareInParameter("Password", CKPGUID_STRING);

    proto->DeclareOutParameter("Master ID", CKPGUID_INT);
    proto->DeclareOutParameter("Error", CKPGUID_MUERROR);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(JoinSession);

    proto->SetBehaviorFlags(CKBEHAVIOR_VARIABLEPARAMETEROUTPUTS);

    proto->SetBehaviorCallbackFct(JoinSessionCallBack);

    *pproto = proto;
    return CK_OK;
}

int JoinSession(const CKBehaviorContext &behcontext)
{
    return MUSessionCommand(behcontext, MU_JOIN);
}

CKERROR JoinSessionCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.Context->GetManagerByGuid(VSMANAGER_GUID) &&
        (behcontext.CallbackMessage == CKM_BEHAVIORATTACH || behcontext.CallbackMessage == CKM_BEHAVIORRESET ||
         behcontext.CallbackMessage == CKM_BEHAVIORLOAD))
    {
        int zero = 0;
        behcontext.Behavior->SetOutputParameterValue(1, &zero);
    }
    return CK_OK;
}
