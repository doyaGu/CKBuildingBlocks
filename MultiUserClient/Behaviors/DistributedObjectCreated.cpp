/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Distributed Object Created
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorDistributedObjectCreatedDecl();
CKERROR CreateDistributedObjectCreatedProto(CKBehaviorPrototype **pproto);
int DistributedObjectCreated(const CKBehaviorContext &behcontext);
CKERROR DistributedObjectCreatedCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorDistributedObjectCreatedDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Distributed Object Created");
    od->SetDescription("Detects the creation of a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x148E2DDA, 0x03D603B8));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateDistributedObjectCreatedProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateDistributedObjectCreatedProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Distributed Object Created");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");
    proto->DeclareInput("Next");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");
    proto->DeclareOutput("Object");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);

    proto->DeclareOutParameter("Creation Time", CKPGUID_MUTIME);
    proto->DeclareOutParameter("Object Name", CKPGUID_STRING);
    proto->DeclareOutParameter("Distributed Object ID", CKPGUID_INT);
    proto->DeclareOutParameter("Owner ID", CKPGUID_INT);

    proto->DeclareSetting("Class", CKPGUID_MUCLASS, "-1");

    proto->DeclareLocalParameter("", CKPGUID_INT, "-1");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(DistributedObjectCreated);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDOUTPUTPARAMS);

    proto->SetBehaviorCallbackFct(DistributedObjectCreatedCallBack);

    *pproto = proto;
    return CK_OK;
}

int DistributedObjectCreated(const CKBehaviorContext &behcontext)
{
    return MUObserve(behcontext, MU_CREATED);
}

CKERROR DistributedObjectCreatedCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.CallbackMessage == CKM_BEHAVIORDETACH ||
        behcontext.CallbackMessage == CKM_BEHAVIORDEACTIVATESCRIPT)
    {
        MUConnection *connection = MUGetConnection(behcontext);
        if (connection)
            connection->Watch(behcontext.Behavior, MU_CREATED, FALSE);
    }
    return MUClassSettings(behcontext, MU_CREATED_OUTPUTS);
}
