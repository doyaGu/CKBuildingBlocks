/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//              User Property Modified
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorUserPropertyModifiedDecl();
CKERROR CreateUserPropertyModifiedProto(CKBehaviorPrototype **pproto);
int UserPropertyModified(const CKBehaviorContext &behcontext);
CKERROR UserPropertyModifiedCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorUserPropertyModifiedDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("User Property Modified");
    od->SetDescription("Returns the value for a user defined property of a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x4B9061E6, 0x151C07BF));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateUserPropertyModifiedProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateUserPropertyModifiedProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("User Property Modified");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");
    proto->DeclareInput("Next Value");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");
    proto->DeclareOutput("New Value");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->DeclareOutParameter("Update Time", CKPGUID_MUTIME);
    proto->DeclareOutParameter("Parameter", CKPGUID_FLOAT);

    proto->DeclareSetting("Class", CKPGUID_MUCLASS, "-1");
    proto->DeclareSetting("Parameter Needed", CKPGUID_STRING);

    proto->DeclareLocalParameter("", CKPGUID_INT, "-1");
    proto->DeclareLocalParameter("", CKPGUID_POINTER);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(UserPropertyModified);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDOUTPUTPARAMS);

    proto->SetBehaviorCallbackFct(UserPropertyModifiedCallBack);

    *pproto = proto;
    return CK_OK;
}

int UserPropertyModified(const CKBehaviorContext &behcontext)
{
    return MUObserve(behcontext, MU_PROPERTY);
}

CKERROR UserPropertyModifiedCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.CallbackMessage == CKM_BEHAVIORDETACH ||
        behcontext.CallbackMessage == CKM_BEHAVIORDEACTIVATESCRIPT)
    {
        MUConnection *connection = MUGetConnection(behcontext);
        if (connection)
            connection->Watch(behcontext.Behavior, MU_PROPERTY, FALSE);
    }
    return MUClassSettings(behcontext, MU_PROPERTY_OUTPUT);
}
