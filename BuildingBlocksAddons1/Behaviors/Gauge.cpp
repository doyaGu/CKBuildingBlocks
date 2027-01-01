/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Gauge
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#define IN_ON               0
#define IN_OFF              1

#define OUT_EXITON          0
#define OUT_EXITOFF         1

#define PIN_PROGRESSION     0
#define PIN_ORIENTATION     1
#define PIN_STRETCH         2

#define PLOCAL_RECT         0

CKObjectDeclaration *FillBehaviorGaugeDecl();
CKERROR CreateGaugeProto(CKBehaviorPrototype **pproto);
int Gauge(const CKBehaviorContext &behcontext);
CKERROR GaugeCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorGaugeDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("Gauge");
    od->SetDescription("Displays a progression bar.");

    /* rem:
    <SPAN CLASS=in>On : </SPAN>Activates the Progression Bar.<BR>
    <SPAN CLASS=in>Off : </SPAN>Deactivates the Progression Bar.<BR>
    <BR>
    <SPAN CLASS=out>Exit On : </SPAN>This output is activated after entering by 'On'.<BR>
    <SPAN CLASS=out>Exit Off : </SPAN>This output is activated after entering by 'Off'.<BR>
    <BR>
    <SPAN CLASS=setting>Size Mode : </SPAN> - <BR>
    <SPAN CLASS=setting>Orientation : </SPAN> - <BR>
    <BR>
    */
    /* Note:
    Activate the "on" entry each time the target of the behavior is modified.
    */
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x6a777fc4, 0x1dc17b23));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateGaugeProto);
    od->SetCompatibleClassId(CKCID_2DENTITY);
    od->SetCategory("Visuals/2D");
    return od;
}

CKERROR CreateGaugeProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Gauge");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Off");

    proto->DeclareInParameter("Bar Progression", CKPGUID_PERCENTAGE, "100");
    proto->DeclareInParameter("Orientation", CKPGUID_SPRITETEXTALIGNMENT, "4");
    proto->DeclareInParameter("Stretch", CKPGUID_BOOL, "TRUE");

    proto->DeclareLocalParameter("", CKPGUID_RECT);

    proto->SetFunction(Gauge);
    proto->SetBehaviorCallbackFct(GaugeCallBack);
    proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);

    *pproto = proto;
    return CK_OK;
}

static void CaptureGaugeRect(CKBehavior *beh, CK2dEntity *ent)
{
    VxRect rect;
    if (ent->IsHomogeneousCoordinates())
        ent->GetHomogeneousRect(rect);
    else
        ent->GetRect(rect);
    beh->SetLocalParameterValue(PLOCAL_RECT, &rect);
}

int Gauge(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CK2dEntity *ent = (CK2dEntity *)beh->GetTarget();

    if (beh->IsInputActive(IN_OFF))
    {
        beh->ActivateInput(IN_OFF, FALSE);
        beh->ActivateOutput(OUT_EXITOFF);
        return CKBR_OK;
    }

    if (beh->IsInputActive(IN_ON))
    {
        beh->ActivateOutput(OUT_EXITON);
        beh->ActivateInput(IN_ON, FALSE);
        if (ent)
            CaptureGaugeRect(beh, ent);
    }

    if (ent)
    {
        if (ent->IsVisible())
        {
            VxRect rect, srcRect, destRect;

            // get pins values
            beh->GetLocalParameterValue(PLOCAL_RECT, &rect);
            float p = 0;
            beh->GetInputParameterValue(PIN_PROGRESSION, &p);
            int orientation = 0;
            beh->GetInputParameterValue(PIN_ORIENTATION, &orientation);
            CKBOOL stretch = TRUE;
            beh->GetInputParameterValue(PIN_STRETCH, &stretch);

            // get entity size
            float w = rect.GetWidth();
            float h = rect.GetHeight();

            // take orientation into account
            destRect = rect;
            float x = 1.0f;
            float y = 1.0f;
            switch (orientation)
            {
            case CKSPRITETEXT_RIGHT:
                x = p;
                break;
            case CKSPRITETEXT_BOTTOM:
                y = p;
                break;
            case CKSPRITETEXT_LEFT:
                x = -p;
                break;
            case CKSPRITETEXT_TOP:
                y = -p;
                break;
            case CKSPRITETEXT_CENTER:
                x = p;
                y = p;
                destRect.left = destRect.left + ((1 - x) * w / 2);
                destRect.top = destRect.top + ((1 - y) * h / 2);
                break;
            case CKSPRITETEXT_VCENTER:
                y = p;
                destRect.top = destRect.top + ((1 - y) * h / 2);
                break;
            case CKSPRITETEXT_HCENTER:
                x = p;
                destRect.left = destRect.left + ((1 - x) * w / 2);
                break;
            }

            // update dest rect
            destRect.right = destRect.left + w * x;
            destRect.bottom = destRect.top + h * y;

            if (destRect.right < destRect.left)
            {
                float tmp = destRect.left;
                destRect.left = destRect.right;
                destRect.right = tmp;
            }
            if (destRect.bottom < destRect.top)
            {
                float tmp = destRect.bottom;
                destRect.bottom = destRect.top;
                destRect.top = tmp;
            }

            // set source rect
            if (!stretch)
            {
                float img_w = 0;
                float img_h = 0;
                if (CKIsChildClassOf(ent, CKCID_SPRITE))
                {
                    img_w = (float)((CKSprite *)ent)->GetWidth();
                    img_h = (float)((CKSprite *)ent)->GetHeight();
                }
                else
                {
                    img_w = 1.0f;
                    img_h = 1.0f;
                    /*
                    CKMaterial * mat = ent->GetMaterial();
                    if (mat)
                    {
                        CKTexture * tex = mat->GetTexture();
                        if (tex)
                        {
                            img_w=(float)tex->GetWidth();
                            img_h=(float)tex->GetHeight();
                        }
                    }
                    */
                }
                srcRect.left = 0;
                srcRect.top = 0;
                if (orientation & CKSPRITETEXT_VCENTER)
                    srcRect.top = srcRect.top + ((1 - y) * img_h * 0.5f);
                if (orientation & CKSPRITETEXT_HCENTER)
                    srcRect.left = srcRect.left + ((1 - x) * img_w * 0.5f);
                if (orientation & CKSPRITETEXT_CENTER)
                {
                    srcRect.left = srcRect.left + ((1 - x) * img_w * 0.5f);
                    srcRect.top = srcRect.top + ((1 - y) * img_h * 0.5f);
                }

                srcRect.right = srcRect.left + img_w * (float)fabs(x);
                srcRect.bottom = srcRect.top + img_h * (float)fabs(y);

                /*
                if (!CKIsChildClassOf(ent,CKCID_SPRITE))
                {
                    srcRect.left=((1-x)*0.5f);
                    srcRect.top=((1-y)*0.5f);
                    srcRect.right=srcRect.left+x;
                    srcRect.bottom=srcRect.top+y;
                }
                */

                ent->UseSourceRect(TRUE);
                ent->SetSourceRect(srcRect);
            }
            else
                ent->UseSourceRect(FALSE);

            // set dest rect
            if (ent->IsHomogeneousCoordinates())
                ent->SetHomogeneousRect(destRect);
            else
                ent->SetRect(destRect);
        }

        return CKBR_ACTIVATENEXTFRAME;
    }
    return CKBR_OK; // error, no target
}

CKERROR GaugeCallBack(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CK2dEntity *ent = (CK2dEntity *)beh->GetTarget();
    if (!ent || !CKIsChildClassOf(ent, CKCID_2DENTITY))
        return CK_OK;
    switch (behcontext.CallbackMessage)
    {
    case CKM_BEHAVIORATTACH:
    case CKM_BEHAVIORLOAD:
        CaptureGaugeRect(beh, ent);
        break;
    case CKM_BEHAVIORRESET:
    case CKM_BEHAVIORDEACTIVATESCRIPT:
    case CKM_BEHAVIORDETACH:
    {
        if (behcontext.Context->IsInClearAll())
            break;
        VxRect rect;
        beh->GetLocalParameterValue(PLOCAL_RECT, &rect);
        ent->UseSourceRect(FALSE);
        if (ent->IsHomogeneousCoordinates())
            ent->SetHomogeneousRect(rect);
        else
            ent->SetRect(rect);
        if (!CKIsChildClassOf(ent, CKCID_SPRITE))
        {
            VxRect full(0.f, 0.f, 1.f, 1.f);
            ent->SetSourceRect(full);
        }
        break;
    }
    }
    return CK_OK;
}
