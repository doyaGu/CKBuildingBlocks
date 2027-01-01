/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Collision Detection
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"
#include "CollisionManager.h"

#define IMPACTFLAGS CKGUID(0x507f4ca4, 0x548e153c)

CKObjectDeclaration *FillBehaviorMultiDetectCollisionDecl();
CKERROR CreateMultiDetectCollisionProto(CKBehaviorPrototype **);
int MultiDetectCollision(const CKBehaviorContext &behcontext);
CKERROR MultiDetectCollisionCallback(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorMultiDetectCollisionDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Multi Collision Detection");
    od->SetDescription("Detects the collision between any 3D objects declared as obstacles.");
    /* rem:
    <SPAN CLASS=in>In: </SPAN>detects collisions and starts the iteration.<BR>
    <SPAN CLASS=in>Loop In: </SPAN>advances to the next impact.<BR>
    <SPAN CLASS=out>Out: </SPAN>is activated when there are no more impacts.<BR>
    <SPAN CLASS=out>Loop Out: </SPAN>is activated once per impact.<BR>
    <SPAN CLASS=pin>Geometry Precision: </SPAN>selects the precision for all obstacles. Automatic uses the obstacle attributes.<BR>
    <SPAN CLASS=pout>Index: </SPAN>zero-based index of the current impact.<BR>
    <SPAN CLASS=setting>Impact Data: </SPAN>selects the optional object parts, faces, vertices, impact point and normal.<BR>
    */
    /* warning:
    - This building block tells at a given time if the object is touching or not an obstacle.<BR>
    If you need to execute this test every 5 behavioral process, you should then loop this building block with a 5 frame link delay.<BR>
    If you need to execute this test at each rendering process, you should then loop this building block with a 1 frame link delay.<BR>
    - Each obstacles to be assigned the "Fixed Obstacle" or "Moving Obstacle" attribute, knowing that only the objects that doesn't move from one frame to another can be safely assigned the "Fixed Obstacle" attribute.<BR>
    */
    od->SetCategory("Collisions/3D Entity");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x56204f09, 0x611101e8));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateMultiDetectCollisionProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(COLLISION_MANAGER_GUID);
    return od;
}

CKERROR CreateMultiDetectCollisionProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Multi Collision Detection");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareInput("Loop In");

    proto->DeclareOutput("Out");
    proto->DeclareOutput("Loop Out");

    proto->DeclareInParameter("Geometry Precision", CKPGUID_OBSTACLEPRECISIONBEH, "Automatic");

    proto->DeclareOutParameter("Index", CKPGUID_INT, "0"); // Index
    proto->DeclareOutParameter("Object 1", CKPGUID_3DENTITY);
    proto->DeclareOutParameter("Object 2", CKPGUID_3DENTITY);
    proto->DeclareOutParameter("Object 1 Part", CKPGUID_3DENTITY);
    proto->DeclareOutParameter("Object 2 Part", CKPGUID_3DENTITY);
    proto->DeclareOutParameter("Object 1 Face", CKPGUID_INT);
    proto->DeclareOutParameter("Object 2 Face", CKPGUID_INT);
    proto->DeclareOutParameter("Object 1 Vertex", CKPGUID_INT);
    proto->DeclareOutParameter("Object 2 Vertex", CKPGUID_INT);
    proto->DeclareOutParameter("Impact Point", CKPGUID_VECTOR);
    proto->DeclareOutParameter("Impact Normal", CKPGUID_VECTOR);

    proto->DeclareSetting("Impact Data", IMPACTFLAGS);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(MultiDetectCollision);
    proto->SetBehaviorCallbackFct(MultiDetectCollisionCallback);

    *pproto = proto;
    return CK_OK;
}

int MultiDetectCollision(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    // we get the current collision manager
    CKContext *ctx = behcontext.Context;
    CKCollisionManager *cm = (CKCollisionManager *)ctx->GetManagerByGuid(COLLISION_MANAGER_GUID);

    if (!cm)
        return CKBR_GENERICERROR;

    int index = 0;
    beh->GetOutputParameterValue(0, &index);

    CK_IMPACTINFO flags = (CK_IMPACTINFO)0;
    beh->GetLocalParameterValue(0, &flags);

    if (beh->IsInputActive(0))
    { // enter by in
        beh->ActivateInput(0, FALSE);

        index = 0;

        // Get the precision of detection
        CK_GEOMETRICPRECISION precis_level = CKCOLLISION_NONE;
        beh->GetInputParameterValue(0, &precis_level);

        // The collision call
        ((CollisionManager *)cm)->DetectCollision(precis_level, flags);
    }
    else
    { // loop In
        beh->ActivateInput(1, FALSE);

        ++index;
    }

    const XArray<ImpactDesc> &array = ((CollisionManager *)cm)->GetImpactArray();

    if (index >= array.Size())
    { // no more impacts in group
        beh->ActivateOutput(0);
        return CKBR_OK;
    }

    // Filling the values
    const ImpactDesc &imp = array[index];

    beh->SetOutputParameterValue(1, &(imp.m_Entity));
    beh->SetOutputParameterValue(2, &(imp.m_ObstacleTouched));
    if (flags & OWNERENTITY)
        beh->SetOutputParameterValue(3, &(imp.m_OwnerEntity));
    if (flags & SUBOBSTACLETOUCHED)
        beh->SetOutputParameterValue(4, &(imp.m_SubObstacleTouched));
    // Version 1 exposes the touched obstacle before the touching object.
    if (flags & TOUCHEDFACE)
        beh->SetOutputParameterValue(5, &(imp.m_TouchedFace));
    if (flags & TOUCHINGFACE)
        beh->SetOutputParameterValue(6, &(imp.m_TouchingFace));
    if (flags & TOUCHEDVERTEX)
        beh->SetOutputParameterValue(7, &(imp.m_TouchedVertex));
    if (flags & TOUCHINGVERTEX)
        beh->SetOutputParameterValue(8, &(imp.m_TouchingVertex));
    if (flags & IMPACTPOINT)
        beh->SetOutputParameterValue(9, &(imp.m_ImpactPoint));
    if (flags & IMPACTNORMAL)
        beh->SetOutputParameterValue(10, &(imp.m_ImpactNormal));

    // For visual debug output of the intersection point...
    //	behcontext.Context->GetRenderManager()->RegisterPoint(imp.m_ImpactPoint,0xFFFF0000);
    //	behcontext.Context->GetRenderManager()->RegisterNormal(VxRay(imp.m_ImpactPoint,imp.m_ImpactNormal,NULL),0xFF0000FF);

    // update the index
    beh->SetOutputParameterValue(0, &index);

    beh->ActivateOutput(1);
    return CKBR_OK;
}

CKERROR MultiDetectCollisionCallback(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    switch (behcontext.CallbackMessage)
    {
    case CKM_BEHAVIORLOAD:
    case CKM_BEHAVIORATTACH:
    case CKM_BEHAVIORSETTINGSEDITED:
    {
        CKDWORD flags = 0;
        beh->GetLocalParameterValue(0, &flags);

        beh->EnableOutputParameter(3, flags & OWNERENTITY);
        beh->EnableOutputParameter(4, flags & SUBOBSTACLETOUCHED);
        beh->EnableOutputParameter(5, flags & TOUCHEDFACE);
        beh->EnableOutputParameter(6, flags & TOUCHINGFACE);
        beh->EnableOutputParameter(7, flags & TOUCHEDVERTEX);
        beh->EnableOutputParameter(8, flags & TOUCHINGVERTEX);
        beh->EnableOutputParameter(9, flags & IMPACTPOINT);
        beh->EnableOutputParameter(10, flags & IMPACTNORMAL);
    }
    break;
    }
    return CKBR_OK;
}
