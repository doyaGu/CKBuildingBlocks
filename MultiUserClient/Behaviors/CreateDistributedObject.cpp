/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Create Distributed Object
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorCreateDistributedObjectDecl();
CKERROR CreateCreateDistributedObjectProto(CKBehaviorPrototype **pproto);
int CreateDistributedObject(const CKBehaviorContext &behcontext);
CKERROR CreateDistributedObjectCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorCreateDistributedObjectDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Create Distributed Object");
    od->SetDescription("Creates a distributed object, and binds it to a BeObject.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x4C9D1539, 0x051C48D9));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateCreateDistributedObjectProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateCreateDistributedObjectProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Create Distributed Object");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Exit In");
    proto->DeclareOutput("Succeeded");
    proto->DeclareOutput("Failed");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);
    proto->DeclareInParameter("Object Name", CKPGUID_STRING);

    proto->DeclareOutParameter("Distributed Object ID", CKPGUID_INT);

    proto->DeclareSetting("Class", CKPGUID_MUCLASS, "-1");

    proto->DeclareLocalParameter("", CKPGUID_INT, "-1");

    proto->DeclareSetting("Timeout", CKPGUID_TIME, "1m 0s 0ms");

    proto->DeclareLocalParameter("", CKPGUID_TIME, "0m 0s 0ms");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(CreateDistributedObject);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDINPUTPARAMS);

    proto->SetBehaviorCallbackFct(CreateDistributedObjectCallBack);

    *pproto = proto;
    return CK_OK;
}

int CreateDistributedObject(const CKBehaviorContext &behcontext)
{
    return MUObjectRequest(behcontext, MU_NEW);
}

CKERROR CreateDistributedObjectCallBack(const CKBehaviorContext &behcontext)
{
    return MUClassSettings(behcontext, MU_CREATE_INPUTS);
}
