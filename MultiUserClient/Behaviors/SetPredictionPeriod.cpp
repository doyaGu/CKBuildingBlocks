/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//              Set Prediction Period
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include "CKMultiuserManager.h"

CKObjectDeclaration *FillBehaviorSetPredictionPeriodDecl();
CKERROR CreateSetPredictionPeriodProto(CKBehaviorPrototype **pproto);
int SetPredictionPeriod(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorSetPredictionPeriodDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Set Prediction Period");
    od->SetDescription("Sets the period used by predicted parameters.");
    od->SetCategory("Multiuser/Distributed Object");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x46235F1B, 0x7D4D3862));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateSetPredictionPeriodProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(MULTIUSER_MANAGER_GUID);
    return od;
}

CKERROR CreateSetPredictionPeriodProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set Prediction Period");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Period", CKPGUID_TIME, "0m 0s 50ms");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(SetPredictionPeriod);

    *pproto = proto;
    return CK_OK;
}

int SetPredictionPeriod(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    CKMultiuserManager *manager = CKMultiuserManager::GetManager(behcontext.Context);
    if (!manager)
        return CKBR_GENERICERROR;
    float period = 50.0f;
    beh->GetInputParameterValue(0, &period);
    if (period > 0.0f)
        manager->m_PredictionPeriod = period;
    return CKBR_OK;
}
