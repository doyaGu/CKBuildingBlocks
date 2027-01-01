/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                Get Sessions List
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetSessionsListDecl();
CKERROR CreateGetSessionsListProto(CKBehaviorPrototype **pproto);
int GetSessionsList(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetSessionsListDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Sessions List");
    od->SetDescription("Returns the list of sessions available on a server.");
    od->SetCategory("Multiuser/Session Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x3FE2615A, 0x37911A60));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetSessionsListProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(VSMANAGER_GUID);
    return od;
}

CKERROR CreateGetSessionsListProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Sessions List");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Out");
    proto->DeclareOutput("Waiting");
    proto->DeclareOutput("Error");
    proto->DeclareOutput("Session");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Session Type", CKPGUID_SERVERGUID, "0,0,0,0");
    proto->DeclareInParameter("List Full Sessions?", CKPGUID_BOOL, "TRUE");
    proto->DeclareInParameter("List Private Sessions?", CKPGUID_BOOL, "TRUE");
    proto->DeclareInParameter("List Locked Sessions?", CKPGUID_BOOL, "TRUE");

    proto->DeclareOutParameter("Sessions", CKPGUID_INT);
    proto->DeclareOutParameter("Session ID", CKPGUID_INT);
    proto->DeclareOutParameter("Session Name", CKPGUID_STRING);
    proto->DeclareOutParameter("Session Master", CKPGUID_STRING);
    proto->DeclareOutParameter("Users", CKPGUID_INT);
    proto->DeclareOutParameter("Max Players", CKPGUID_INT);
    proto->DeclareOutParameter("Full?", CKPGUID_BOOL);
    proto->DeclareOutParameter("Private?", CKPGUID_BOOL);
    proto->DeclareOutParameter("Locked?", CKPGUID_BOOL);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetSessionsList);

    proto->SetBehaviorFlags(CKBEHAVIOR_VARIABLEPARAMETEROUTPUTS);

    *pproto = proto;
    return CK_OK;
}

int GetSessionsList(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    if (!connection)
        return MUFail(beh, 2);
    if (beh->IsInputActive(0))
    {
        beh->ActivateInput(0, FALSE);
        if (!connection->ListSessions(beh))
            return MUFail(beh, 2, CKBR_OK);
        beh->ActivateOutput(1);
        return CKBR_ACTIVATENEXTFRAME;
    }
    if (beh->IsInputActive(1))
        beh->ActivateInput(1, FALSE);
    else
    {
        int count = connection->GetSessionCount();
        if (count < 0)
            return CKBR_ACTIVATENEXTFRAME;
        beh->SetOutputParameterValue(0, &count);
        if (!count)
        {
            char empty[] = "";
            for (int i = 1; i < 9; ++i)
                if (i == 2 || i == 3)
                    beh->SetOutputParameterValue(i, empty, 1);
                else
                    beh->SetOutputParameterValue(i, &count);
            beh->ActivateOutput(0);
            return CKBR_OK;
        }
    }
    const MUSession *session = connection->NextSession(beh);
    if (!session)
    {
        beh->ActivateOutput(0);
        return CKBR_OK;
    }
    int id = session->ID, users = session->Users, maxPlayers = session->MaxPlayers;
    beh->SetOutputParameterValue(1, &id);
    beh->SetOutputParameterValue(2, (void *)session->Name.CStr(), session->Name.Length() + 1);
    beh->SetOutputParameterValue(3, (void *)session->Master.CStr(), session->Master.Length() + 1);
    beh->SetOutputParameterValue(4, &users);
    beh->SetOutputParameterValue(5, &maxPlayers);
    for (int i = 0; i < 3; ++i)
    {
        CKBOOL value = (session->Flags & (1 << i)) != 0;
        beh->SetOutputParameterValue(6 + i, &value);
    }
    connection->ReadSessionParameters(beh, 9);
    beh->ActivateOutput(3);
    return CKBR_OK;
}
