/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Network Send Array Message
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorNetworkSendArrayMessageDecl();
CKERROR CreateNetworkSendArrayMessageProto(CKBehaviorPrototype **pproto);
int NetworkSendArrayMessage(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorNetworkSendArrayMessageDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Network Send Array Message");
    od->SetDescription(
        "Sends the contents of an array as a message to a specific user or to all users of in current session.");
    od->SetCategory("Multiuser/Message Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x0D2A5943, 0x499E1E23));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateNetworkSendArrayMessageProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateNetworkSendArrayMessageProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Network Send Array Message");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Message", CKPGUID_MESSAGE);
    proto->DeclareInParameter("Dest (User ID)", CKPGUID_INT);
    proto->DeclareInParameter("Array", CKPGUID_DATAARRAY);
    proto->DeclareInParameter("Starting Row", CKPGUID_INT, "0");
    proto->DeclareInParameter("Ending Row", CKPGUID_INT, "-1");
    proto->DeclareInParameter("Starting Column", CKPGUID_INT, "0");
    proto->DeclareInParameter("Ending Column", CKPGUID_INT, "-1");

    proto->DeclareSetting("Reliable?", CKPGUID_BOOL, "TRUE");
    proto->DeclareSetting("Single?", CKPGUID_BOOL, "FALSE");
    proto->DeclareSetting("Exclude Master?", CKPGUID_BOOL, "FALSE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(NetworkSendArrayMessage);

    proto->SetBehaviorFlags(CKBEHAVIOR_MESSAGESENDER);

    *pproto = proto;
    return CK_OK;
}

int NetworkSendArrayMessage(const CKBehaviorContext &behcontext)
{
    return MUSend(behcontext, TRUE, FALSE);
}
