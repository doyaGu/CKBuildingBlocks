/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//           Network Send Message To List
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorNetworkSendMessageToListDecl();
CKERROR CreateNetworkSendMessageToListProto(CKBehaviorPrototype **pproto);
int NetworkSendMessageToList(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorNetworkSendMessageToListDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Network Send Message To List");
    od->SetDescription("Sends a message to a list of users in the current session.");
    od->SetCategory("Multiuser/Message Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x39CA25D3, 0x14F14DC3));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateNetworkSendMessageToListProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateNetworkSendMessageToListProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Network Send Message To List");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Message", CKPGUID_MESSAGE);
    proto->DeclareInParameter("Dests (Users IDs)", CKPGUID_DATAARRAY);

    proto->DeclareSetting("Reliable?", CKPGUID_BOOL, "TRUE");
    proto->DeclareSetting("Single?", CKPGUID_BOOL, "FALSE");
    proto->DeclareSetting("Exclude Local Client?", CKPGUID_BOOL, "FALSE");
    proto->DeclareSetting("Exclude Master?", CKPGUID_BOOL, "FALSE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(NetworkSendMessageToList);

    proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)(CKBEHAVIOR_VARIABLEPARAMETERINPUTS | CKBEHAVIOR_MESSAGESENDER));

    *pproto = proto;
    return CK_OK;
}

int NetworkSendMessageToList(const CKBehaviorContext &behcontext)
{
    return MUSend(behcontext, FALSE, TRUE);
}
