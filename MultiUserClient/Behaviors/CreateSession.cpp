/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                  Create Session
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorCreateSessionDecl();
CKERROR CreateCreateSessionProto(CKBehaviorPrototype **pproto);
int CreateSession(const CKBehaviorContext &behcontext);
CKERROR CreateSessionCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorCreateSessionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Create Session");
    od->SetDescription("Creates a session on a server.");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x47D00915, 0x30B4050E));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateCreateSessionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateCreateSessionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Create Session");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("Create");

    proto->DeclareOutput("Created");
    proto->DeclareOutput("Waiting For Answer");
    proto->DeclareOutput("Error");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Session Type", CKPGUID_SERVERGUID, "0,0,0,0");
    proto->DeclareInParameter("Session Name", CKPGUID_STRING);
    proto->DeclareInParameter("Maximum Players", CKPGUID_INT, "2");
    proto->DeclareInParameter("Password", CKPGUID_STRING);

    proto->DeclareOutParameter("Session ID", CKPGUID_INT);
    proto->DeclareOutParameter("Maximum Players", CKPGUID_INT);
    proto->DeclareOutParameter("Error", CKPGUID_MUERROR);

    proto->DeclareSetting("Long Session", CKPGUID_BOOL, "FALSE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(CreateSession);

    proto->SetBehaviorFlags(CKBEHAVIOR_VARIABLEPARAMETERINPUTS);

    proto->SetBehaviorCallbackFct(CreateSessionCallBack);

    *pproto = proto;
    return CK_OK;
}

int CreateSession(const CKBehaviorContext &behcontext)
{
    return MUSessionCommand(behcontext, MU_CREATE);
}

CKERROR CreateSessionCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.Context->GetManagerByGuid(VSMANAGER_GUID) &&
        (behcontext.CallbackMessage == CKM_BEHAVIORATTACH || behcontext.CallbackMessage == CKM_BEHAVIORRESET ||
         behcontext.CallbackMessage == CKM_BEHAVIORLOAD))
    {
        int zero = 0;
        behcontext.Behavior->SetOutputParameterValue(0, &zero);
        behcontext.Behavior->SetOutputParameterValue(1, &zero);
        behcontext.Behavior->SetOutputParameterValue(2, &zero);
    }
    return CK_OK;
}
