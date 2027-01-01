/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Get Texture Info
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

CKObjectDeclaration *FillBehaviorGetTextureInfoDecl();
CKERROR CreateGetTextureInfoProto(CKBehaviorPrototype **);
int GetTextureInfo(const CKBehaviorContext &behcontext);

//-------------------------------------------------
// Declaration
//-------------------------------------------------
CKObjectDeclaration *FillBehaviorGetTextureInfoDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Get Texture Info");

    od->SetDescription("Gets informations (filename and priority) about a texture.");
    od->SetCategory("Narratives/Object Management");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x250c4d8d, 0x288960d9));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGetTextureInfoProto);
    od->SetCompatibleClassId(CKCID_TEXTURE);
    return od;
}

//-------------------------------------------------
// Prototype
//-------------------------------------------------
CKERROR CreateGetTextureInfoProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Get Texture Info");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Exist");
    proto->DeclareOutput("Empty");

    proto->DeclareOutParameter("FileName", CKPGUID_STRING);
    proto->DeclareOutParameter("Priority", CKPGUID_INT);

    proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);
    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(GetTextureInfo);

    *pproto = proto;
    return CK_OK;
}

//-------------------------------------------------
// Function
//-------------------------------------------------
int GetTextureInfo(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    beh->ActivateInput(0, FALSE);

    CKTexture *texture = (CKTexture *)beh->GetTarget();
    if (!texture)
        return CKERR_OUTOFMEMORY;

    CKSTRING name = texture->GetMovieFileName();
    if (!name)
        name = texture->GetSlotFileName(0);
    char empty[] = "";
    CKPathSplitter path(name ? name : empty);

    XString fileName = path.GetName();
    fileName << path.GetExtension();

    beh->SetOutputParameterValue(0, (void *)(fileName.Length() ? fileName.Str() : empty), fileName.Length() + 1);

    int priority = texture->GetPriority();
    beh->SetOutputParameterValue(1, &priority);

    if (texture->GetHeight() == -1 && texture->GetWidth() == -1)
        beh->ActivateOutput(1);
    else
        beh->ActivateOutput(0);

    return CKBR_OK;
}