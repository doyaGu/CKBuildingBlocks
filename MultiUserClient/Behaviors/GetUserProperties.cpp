/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//               Get User Properties
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorGetUserPropertiesDecl();
CKERROR CreateGetUserPropertiesProto(CKBehaviorPrototype **pproto);
int GetUserProperties(const CKBehaviorContext &behcontext);
CKERROR GetUserPropertiesCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGetUserPropertiesDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get User Properties");
    od->SetDescription("Gets user property values for a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x6CC9154D, 0x6EA87FED));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetUserPropertiesProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateGetUserPropertiesProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get User Properties");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->DeclareSetting("Class", CKPGUID_MUCLASS, "-1");

    proto->DeclareLocalParameter("", CKPGUID_INT, "-1");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetUserProperties);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDOUTPUTPARAMS);

    proto->SetBehaviorCallbackFct(GetUserPropertiesCallBack);

    *pproto = proto;
    return CK_OK;
}

int GetUserProperties(const CKBehaviorContext &behcontext)
{
    return MUObserve(behcontext, MU_PROPERTIES);
}

CKERROR GetUserPropertiesCallBack(const CKBehaviorContext &behcontext)
{
    if (behcontext.CallbackMessage == CKM_BEHAVIORDETACH ||
        behcontext.CallbackMessage == CKM_BEHAVIORDEACTIVATESCRIPT)
    {
        MUConnection *connection = MUGetConnection(behcontext);
        if (connection)
            connection->Watch(behcontext.Behavior, MU_PROPERTIES, FALSE);
    }
    return MUClassSettings(behcontext, MU_GET_OUTPUTS);
}
