/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//               Network Send Message
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorNetworkSendMessageDecl();
CKERROR CreateNetworkSendMessageProto(CKBehaviorPrototype **pproto);
int NetworkSendMessage(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorNetworkSendMessageDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Network Send Message");
    od->SetDescription("Sends a message to a specific user or to all users in the current session.");
    od->SetCategory("Multiuser/Message Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x1C985A48, 0x34A16F1E));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateNetworkSendMessageProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateNetworkSendMessageProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Network Send Message");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Message", CKPGUID_MESSAGE);
    proto->DeclareInParameter("Dest (User ID)", CKPGUID_INT);

    proto->DeclareSetting("Reliable?", CKPGUID_BOOL, "TRUE");
    proto->DeclareSetting("Single?", CKPGUID_BOOL, "FALSE");
    proto->DeclareSetting("Exclude Master?", CKPGUID_BOOL, "FALSE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(NetworkSendMessage);

    proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)(CKBEHAVIOR_VARIABLEPARAMETERINPUTS | CKBEHAVIOR_MESSAGESENDER));

    *pproto = proto;
    return CK_OK;
}

int NetworkSendMessage(const CKBehaviorContext &behcontext)
{
    return MUSend(behcontext, FALSE, FALSE);
}
