/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//               Set User Properties
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorSetUserPropertiesDecl();
CKERROR CreateSetUserPropertiesProto(CKBehaviorPrototype **pproto);
int SetUserProperties(const CKBehaviorContext &behcontext);
CKERROR SetUserPropertiesCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorSetUserPropertiesDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Set User Properties");
    od->SetDescription("Sets user property values for a distributed object.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x2618006E, 0x21B3779D));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateSetUserPropertiesProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateSetUserPropertiesProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set User Properties");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Connection ID", CKPGUID_INT);
    proto->DeclareInParameter("Object", CKPGUID_BEOBJECT);

    proto->DeclareSetting("Class", CKPGUID_MUCLASS, "-1");

    proto->DeclareLocalParameter("", CKPGUID_INT, "-1");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(SetUserProperties);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDINPUTPARAMS);

    proto->SetBehaviorCallbackFct(SetUserPropertiesCallBack);

    *pproto = proto;
    return CK_OK;
}

int SetUserProperties(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    if (connection && connection->GetState() == MU_IN)
    {
        CKBeObject *obj = (CKBeObject *)beh->GetInputParameterObject(1);
        if (obj)
            connection->SetProperties(beh, obj);
    }
    return CKBR_OK;
}

CKERROR SetUserPropertiesCallBack(const CKBehaviorContext &behcontext)
{
    return MUClassSettings(behcontext, MU_SET_INPUTS);
}
