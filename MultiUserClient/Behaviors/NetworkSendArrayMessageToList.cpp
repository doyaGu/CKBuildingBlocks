/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//        Network Send Array Message To List
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorNetworkSendArrayMessageToListDecl();
CKERROR CreateNetworkSendArrayMessageToListProto(CKBehaviorPrototype **pproto);
int NetworkSendArrayMessageToList(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorNetworkSendArrayMessageToListDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Network Send Array Message To List");
    od->SetDescription("Sends the contents of an array as a message to a list of users in the current session.");
    od->SetCategory("Multiuser/Message Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x36026D85, 0x002A4B6F));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateNetworkSendArrayMessageToListProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateNetworkSendArrayMessageToListProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Network Send Array Message To List");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Message", CKPGUID_MESSAGE);
    proto->DeclareInParameter("Dests (User IDs)", CKPGUID_DATAARRAY);
    proto->DeclareInParameter("Array", CKPGUID_DATAARRAY);
    proto->DeclareInParameter("Starting Row", CKPGUID_INT, "0");
    proto->DeclareInParameter("Ending Row", CKPGUID_INT, "-1");
    proto->DeclareInParameter("Starting Column", CKPGUID_INT, "0");
    proto->DeclareInParameter("Ending Column", CKPGUID_INT, "-1");

    proto->DeclareSetting("Reliable?", CKPGUID_BOOL, "TRUE");
    proto->DeclareSetting("Single?", CKPGUID_BOOL, "FALSE");
    proto->DeclareSetting("Exclude Local Client?", CKPGUID_BOOL, "FALSE");
    proto->DeclareSetting("Exclude Master?", CKPGUID_BOOL, "FALSE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(NetworkSendArrayMessageToList);

    proto->SetBehaviorFlags(CKBEHAVIOR_MESSAGESENDER);

    *pproto = proto;
    return CK_OK;
}

int NetworkSendArrayMessageToList(const CKBehaviorContext &behcontext)
{
    return MUSend(behcontext, TRUE, TRUE);
}
