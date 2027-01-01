/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//                    CD Player
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

CKObjectDeclaration *FillBehaviorCDPlayerDecl();
CKERROR CreateCDPlayerProto(CKBehaviorPrototype **pproto);
int CDPlayer(const CKBehaviorContext &behcontext);
CKERROR CDPlayerCallback(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorCDPlayerDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("CD Player");
    od->SetDescription("Plays soundtracks from an audio CD (v2).");
    od->SetCategory("Sounds/Audio CD");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x3dec4ae1, 0x72ae2cd6));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateCDPlayerProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    od->NeedManager(SOUND_MANAGER_GUID);
    return od;
}

CKERROR CreateCDPlayerProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("CD Player");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("Play");
    proto->DeclareInput("Stop");
    proto->DeclareInput("Pause/Resume");

    proto->DeclareInParameter("First Track", CKPGUID_INT, "1");
    proto->DeclareInParameter("Last Track", CKPGUID_INT, "1");
    proto->DeclareInParameter("Starting Time", CKPGUID_TIME, "0m 0s 0ms");
    proto->DeclareInParameter("Ending Time", CKPGUID_TIME, "0m 0s 0ms");
    proto->DeclareLocalParameter(NULL, CKPGUID_VOIDBUF);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(CDPlayer);
    proto->SetBehaviorCallbackFct(CDPlayerCallback);
    *pproto = proto;
    return CK_OK;
}

struct CDPlayback
{
    unsigned int device;
    int mode;
    int first, last;
    int start, end;
};

static CDPlayback *PlaybackState(CKBehavior *beh)
{
    CKParameterLocal *local = beh->GetLocalParameter(0);
    if (!local || local->GetDataSize() != sizeof(CDPlayback))
        return NULL;
    return (CDPlayback *)beh->GetLocalParameterWriteDataPtr(0);
}

#ifdef _WIN32
static DWORD TrackPosition(int track, int ms)
{
    // Preserve the original conversion of the sub-second remainder to TMSF.
    return MCI_MAKE_TMSF(track, ms / 60000, ms % 60000 / 1000, (ms % 1000) * 1000 / 75);
}

static void PlayTracks(CDPlayback *cd)
{
    if (!cd->device)
    {
        MCI_OPEN_PARMSA open = {0};
        open.lpstrDeviceType = "cdaudio";
        if (mciSendCommandA(0, MCI_OPEN, MCI_OPEN_TYPE, (DWORD_PTR)&open))
            return;
        cd->device = open.wDeviceID;
        cd->mode = MCI_MODE_STOP;
    }

    int last = cd->last;
    if (cd->first < cd->last)
        ++last;
    else if (cd->first == cd->last && !cd->end)
    {
        ++last;
        if (cd->mode != MCI_MODE_PAUSE)
            cd->start = 0;
    }

    MCI_SET_PARMS format = {0};
    format.dwTimeFormat = MCI_FORMAT_TMSF;
    if (mciSendCommandA(cd->device, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD_PTR)&format))
        return;
    MCI_PLAY_PARMS play = {0};
    play.dwFrom = TrackPosition(cd->first, cd->start);
    play.dwTo = TrackPosition(last, cd->end);
    if (!mciSendCommandA(cd->device, MCI_PLAY, MCI_FROM | MCI_TO, (DWORD_PTR)&play))
        cd->mode = MCI_MODE_PLAY;
}

static void StopTracks(CDPlayback *cd, CKBOOL close)
{
    if (!cd->device)
        return;
    if (!mciSendCommandA(cd->device, MCI_STOP, 0, 0))
        cd->mode = MCI_MODE_STOP;
    MCI_GENERIC_PARMS params = {0};
    if (close && !mciSendCommandA(cd->device, MCI_CLOSE, MCI_OPEN_TYPE, (DWORD_PTR)&params))
        cd->device = 0;
}

static void PauseTracks(CDPlayback *cd)
{
    if (cd->mode == MCI_MODE_PAUSE)
    {
        PlayTracks(cd);
        cd->mode = MCI_MODE_PLAY;
    }
    else if (cd->mode == MCI_MODE_PLAY)
    {
        MCI_STATUS_PARMS status = {0};
        status.dwItem = MCI_STATUS_POSITION;
        if (mciSendCommandA(cd->device, MCI_STATUS, MCI_STATUS_ITEM, (DWORD_PTR)&status))
            return;
        cd->first = MCI_TMSF_TRACK(status.dwReturn);
        cd->start = 1000 * (60 * MCI_TMSF_MINUTE(status.dwReturn) + MCI_TMSF_SECOND(status.dwReturn)) +
                    MCI_TMSF_FRAME(status.dwReturn) * 75 / 1000;
        StopTracks(cd, FALSE);
        cd->mode = MCI_MODE_PAUSE;
    }
}
#endif

int CDPlayer(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CDPlayback *cd = PlaybackState(beh);
    if (!cd)
        return CKBR_OK;

    if (beh->IsInputActive(0))
    {
        beh->ActivateInput(0, FALSE);
        cd->first = cd->last = 1;
        beh->GetInputParameterValue(0, &cd->first);
        beh->GetInputParameterValue(1, &cd->last);
        if (beh->GetInputParameter(2)->GetGUID() == CKPGUID_INT)
        {
            cd->start = cd->end = 0;
            beh->GetInputParameterValue(2, &cd->start);
            beh->GetInputParameterValue(3, &cd->end);
        }
        else
        {
            float start = 0, end = 0;
            beh->GetInputParameterValue(2, &start);
            beh->GetInputParameterValue(3, &end);
            cd->start = (int)start;
            cd->end = (int)end;
        }
#ifdef _WIN32
        PlayTracks(cd);
#endif
    }
    if (beh->IsInputActive(1))
    {
        beh->ActivateInput(1, FALSE);
#ifdef _WIN32
        StopTracks(cd, TRUE);
#endif
    }
    if (beh->IsInputActive(2))
    {
        beh->ActivateInput(2, FALSE);
#ifdef _WIN32
        PauseTracks(cd);
#endif
    }
    return CKBR_OK;
}

CKERROR CDPlayerCallback(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    if (behcontext.CallbackMessage == CKM_BEHAVIORATTACH || behcontext.CallbackMessage == CKM_BEHAVIORLOAD)
    {
        CDPlayback state = {0, 0, 1, 1, 0, 0};
#ifdef _WIN32
        state.mode = MCI_MODE_STOP;
#endif
        beh->SetLocalParameterValue(0, &state, sizeof(state));
        return CK_OK;
    }
#ifdef _WIN32
    CDPlayback *cd = PlaybackState(beh);
    if (cd)
    {
        switch (behcontext.CallbackMessage)
        {
        case CKM_BEHAVIORDETACH:
        case CKM_BEHAVIORRESET:
            StopTracks(cd, TRUE);
            break;
        case CKM_BEHAVIORPAUSE:
        case CKM_BEHAVIORRESUME:
            PauseTracks(cd);
            break;
        }
    }
#endif
    return CK_OK;
}
