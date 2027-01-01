/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            AddToScene
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

CKObjectDeclaration *FillBehaviorAddToSceneDecl();
CKERROR CreateAddToSceneProto(CKBehaviorPrototype **);
int AddToScene(const CKBehaviorContext &context);

CKObjectDeclaration *FillBehaviorAddToSceneDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Add Object To Scene");
    od->SetDescription("Add an object to a specified scene.");
    /* rem:
    <SPAN CLASS=in>In: </SPAN>triggers the process.<BR>
    <SPAN CLASS=out>Out: </SPAN>is activated when the process is completed.<BR>
    <BR>
    <SPAN CLASS=pin>Scene: </SPAN>the scene name. NULL means the current scene.<BR>
    <BR>
    */
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x4f7d5221, 0x4c852520));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateAddToSceneProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->SetCategory("Narratives/Scene Management");
    return od;
}

CKERROR CreateAddToSceneProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Add Object To Scene");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");
    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Scene", CKPGUID_SCENE);

    proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);
    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(AddToScene);

    *pproto = proto;
    return CK_OK;
}

int AddToScene(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);

    // We get the target object
    CKSceneObject *sceneobject = (CKSceneObject *)beh->GetTarget();
    if (!sceneobject)
        return CKBR_OWNERERROR;

    // we get the scene
    CKScene *scene = (CKScene *)beh->GetInputParameterObject(0);
    if (!scene)
        scene = behcontext.CurrentScene;
    if (!scene)
        return CKBR_PARAMETERERROR;

    // we add the object to the scene
    scene->AddObjectToScene(sceneobject);
    return CKBR_OK;
}
