/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//               Network Wait Message
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorNetworkWaitMessageDecl();
CKERROR CreateNetworkWaitMessageProto(CKBehaviorPrototype **pproto);
int NetworkWaitMessage(const CKBehaviorContext &behcontext);
CKERROR NetworkWaitMessageCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorNetworkWaitMessageDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Network Wait Message");
    od->SetDescription("Waits for a network message from other users in the current session.");
    od->SetCategory("Multiuser/Message Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x24DF70AF, 0x47446657));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateNetworkWaitMessageProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateNetworkWaitMessageProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Network Wait Message");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareInput("Stop");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Out");
    proto->DeclareOutput("Message");
    proto->DeclareOutput("Error");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Message", CKPGUID_MESSAGE);

    proto->DeclareOutParameter("Sender (User ID)", CKPGUID_INT);
    proto->DeclareOutParameter("Private ?", CKPGUID_BOOL);

    proto->DeclareLocalParameter("", CKPGUID_INT, "0");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(NetworkWaitMessage);

    proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)(CKBEHAVIOR_VARIABLEPARAMETEROUTPUTS | CKBEHAVIOR_MESSAGERECEIVER));

    proto->SetBehaviorCallbackFct(NetworkWaitMessageCallBack);

    *pproto = proto;
    return CK_OK;
}

int NetworkWaitMessage(const CKBehaviorContext &behcontext)
{
    return MUWait(behcontext, FALSE);
}

CKERROR NetworkWaitMessageCallBack(const CKBehaviorContext &behcontext)
{
    return MUStopListening(behcontext);
}
