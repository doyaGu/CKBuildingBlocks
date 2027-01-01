/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//            Control Distributed Object
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorControlDistributedObjectDecl();
CKERROR CreateControlDistributedObjectProto(CKBehaviorPrototype **pproto);
int ControlDistributedObject(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorControlDistributedObjectDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Control Distributed Object");
    od->SetDescription("Takes control of a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x7EA91CA2, 0x6F9357C3));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateControlDistributedObjectProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateControlDistributedObjectProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Control Distributed Object");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Exit In");
    proto->DeclareOutput("Succeeded");
    proto->DeclareOutput("Failed");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->DeclareSetting("Timeout", CKPGUID_TIME, "1m 0s 0ms");

    proto->DeclareLocalParameter("", CKPGUID_TIME, "0m 0s 0ms");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(ControlDistributedObject);

    *pproto = proto;
    return CK_OK;
}

int ControlDistributedObject(const CKBehaviorContext &behcontext)
{
    return MUObjectRequest(behcontext, MU_TAKE);
}
