/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Network Wait Array Message
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorNetworkWaitArrayMessageDecl();
CKERROR CreateNetworkWaitArrayMessageProto(CKBehaviorPrototype **pproto);
int NetworkWaitArrayMessage(const CKBehaviorContext &behcontext);
CKERROR NetworkWaitArrayMessageCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorNetworkWaitArrayMessageDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Network Wait Array Message");
    od->SetDescription(
        "Waits for network messages from other users in the current session and writes the data to an array.");
    od->SetCategory("Multiuser/Message Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x00EA3EAE, 0x022D7E20));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateNetworkWaitArrayMessageProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateNetworkWaitArrayMessageProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Network Wait Array Message");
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
    proto->DeclareInParameter("Array", CKPGUID_DATAARRAY);
    proto->DeclareInParameter("First Column", CKPGUID_INT, "0");
    proto->DeclareInParameter("Append ?", CKPGUID_BOOL, "FALSE");

    proto->DeclareOutParameter("Sender (User ID)", CKPGUID_INT);
    proto->DeclareOutParameter("Private ?", CKPGUID_BOOL);

    proto->DeclareLocalParameter("", CKPGUID_INT, "0");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(NetworkWaitArrayMessage);

    proto->SetBehaviorFlags(CKBEHAVIOR_MESSAGERECEIVER);

    proto->SetBehaviorCallbackFct(NetworkWaitArrayMessageCallBack);

    *pproto = proto;
    return CK_OK;
}

int NetworkWaitArrayMessage(const CKBehaviorContext &behcontext)
{
    return MUWait(behcontext, TRUE);
}

CKERROR NetworkWaitArrayMessageCallBack(const CKBehaviorContext &behcontext)
{
    return MUStopListening(behcontext);
}
