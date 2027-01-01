/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                  Set Prediction
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorSetPredictionDecl();
CKERROR CreateSetPredictionProto(CKBehaviorPrototype **pproto);
int SetPrediction(const CKBehaviorContext &behcontext);
CKERROR SetPredictionCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorSetPredictionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Set Prediction");
    od->SetDescription("Modifies prediction settings for a distributed object property (native or user).");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x413178B0, 0x7EBF56C3));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateSetPredictionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateSetPredictionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set Prediction");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareSetting("Class", CKPGUID_MUCLASS, "-1");
    proto->DeclareSetting("Parameter Name", CKPGUID_STRING);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(SetPrediction);

    proto->SetBehaviorFlags(CKBEHAVIOR_INTERNALLYCREATEDINPUTS);

    proto->SetBehaviorCallbackFct(SetPredictionCallBack);

    *pproto = proto;
    return CK_OK;
}

int SetPrediction(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    CKMultiuserManager *manager = CKMultiuserManager::GetManager(behcontext.Context);
    if (!manager)
        return CKBR_GENERICERROR;
    int type = -1;
    beh->GetLocalParameterValue(0, &type);
    const char *name = (const char *)beh->GetLocalParameterReadDataPtr(1);
    if (type >= 0 && name)
        manager->SetPrediction(type, name, beh);
    return CKBR_OK;
}

CKERROR SetPredictionCallBack(const CKBehaviorContext &behcontext)
{
    return MUClassSettings(behcontext, MU_PREDICTION);
}
