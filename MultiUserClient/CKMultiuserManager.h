#ifndef MULTIUSERCLIENT_CKMULTIUSERMANAGER_H
#define MULTIUSERCLIENT_CKMULTIUSERMANAGER_H

#include "CKAll.h"
#include "XClassArray.h"

#define MULTIUSER_MANAGER_GUID CKGUID(0x14EF3294, 0x7D9D118B)
#define VSMANAGER_GUID CKGUID(0x09BF5763, 0x63575CEC)
#define CKPGUID_MUCLASS CKGUID(0x3A6326F3, 0x224F2AA7)
#define CKPGUID_MUSTATE CKGUID(0x2D397C0A, 0x6BB56E48)
#define CKPGUID_MUTIME CKGUID(0x1BB75BC0, 0x33D65818)
#define CKPGUID_MUERROR CKGUID(0x33E95413, 0x7A043413)
#define CKPGUID_SERVERGUID CKGUID(0x7D8B49DA, 0x70543E08)

struct MultiuserTime
{
    int Periods;
    float Milliseconds;
};

enum MUState
{
    MU_OUT,
    MU_ENTERING,
    MU_IN,
    MU_LEAVING
};
enum MUCommand
{
    MU_CREATE = 1103,
    MU_JOIN = 1104,
    MU_LEAVE = 1105,
    MU_LEAVE_CLIENT = 1106,
    MU_LOCK = 1107,
    MU_UNLOCK = 1108
};
enum MUEvent
{
    MU_INCOMING,
    MU_OUTGOING,
    MU_RENAMED,
    MU_CREATED,
    MU_DESTROYED,
    MU_PROPERTY,
    MU_OWNER,
    MU_PROPERTIES
};
enum MUObjectAction
{
    MU_NEW,
    MU_TAKE,
    MU_RELEASE,
    MU_DESTROY,
    MU_BIND
};

enum MUAnswerState
{
    MU_PENDING,
    MU_SUCCESS,
    MU_FAILURE
};

struct MUAnswer
{
    int State, Error, Session, MaxPlayers, Master;
};

struct MUSession
{
    int ID, Users, MaxPlayers, Flags;
    XString Name, Master;
};

// The transport owns its connection and all returned records. Do not cast a
// VSManager2 object from a different SDK to this interface.
class MUConnection
{
public:
    virtual ~MUConnection() {}
    virtual CKBOOL IsMaster() const = 0;
    virtual MUState GetState() const = 0;
    virtual CKBOOL WasRemoved() const = 0;
    virtual MultiuserTime GetTime() const = 0;
    virtual int StartCommand(MUCommand command, CKBehavior *beh) = 0;
    virtual const MUAnswer *GetAnswer(MUCommand command) = 0;
    virtual void EndCommand(MUCommand command, CKBehavior *beh) = 0;
    virtual CKBOOL ListSessions(CKBehavior *beh) = 0;
    virtual int GetSessionCount() const = 0;
    virtual const MUSession *NextSession(CKBehavior *beh) = 0;
    // Read the next extra field from a successful join or the current list entry.
    virtual void ReadSessionParameter(CKParameterOut *output) = 0;
    void ReadSessionParameters(CKBehavior *beh, int first);
    virtual void SetUserName(const char *name) = 0;
    virtual void RemoveUser(int user) = 0;
    virtual CKBOOL NextUser(MUEvent event, int &id, XString &name) = 0;
    virtual void Send(CKBehavior *beh, CKBOOL array, CKBOOL list) = 0;
    virtual void Listen(CKBehavior *beh, int message, CKBOOL start) = 0;
    virtual CKBOOL ReadMessage(CKBehavior *beh, int message, int index, CKBOOL array) = 0;
    virtual CKBOOL Watch(CKBehavior *beh, MUEvent event, CKBOOL start) = 0;
    virtual void NextEvent(CKBehavior *beh, MUEvent event) = 0;
    virtual CKBOOL ObjectCommand(CKBehavior *beh, MUObjectAction action, CKBeObject *object) = 0;
    virtual int ObjectStatus(CKBeObject *object, int &id) = 0;
    virtual int GetOwner(CKBeObject *object, CKBOOL &self) = 0;
    virtual void SetProperties(CKBehavior *beh, CKBeObject *object) = 0;
};

enum MUPropertyBinding
{
    MU_VALUE,
    MU_POSITION,
    MU_ROTATION,
    MU_SCALE,
    MU_LOCAL_POSITION,
    MU_LOCAL_ROTATION,
    MU_WORLD_SCALE,
    MU_ANIMATIONS,
    MU_VISIBILITY,
    MU_RECTANGLE,
    MU_ATTENUATION,
    MU_COLOR,
    MU_RANGE,
    MU_AMBIENT,
    MU_DIFFUSE,
    MU_SPECULAR,
    MU_EMISSIVE,
    MU_POWER,
    MU_BLEND
};

struct MUPredictionSettings
{
    MUPredictionSettings()
        : MinSend(1), MaxSend(0), Threshold(0), ToleranceMin(0), ToleranceMax(0), MediumAngle(0.7853982f),
          LargeAngle(1.5707964f), FollowSpeed(1.0f), MaxWait(0)
    {
    }
    int MinSend, MaxSend;
    float Threshold, ToleranceMin, ToleranceMax, MediumAngle, LargeAngle, FollowSpeed;
    int MaxWait;
};

struct MUProperty
{
    XString Name;
    CKGUID Type;
    CKBOOL Predict;
    MUPropertyBinding Binding = MU_VALUE;
    CKBOOL Unreliable = FALSE;
    MUPredictionSettings Settings;
};

struct MUClass
{
    int ID;
    XString Name;
    CKGUID ObjectType;
    XClassArray<MUProperty> Properties;
    CKBYTE Flags = 0;

    const MUProperty *FindProperty(const char *name) const;
};

enum MUClassBehavior
{
    MU_CREATE_INPUTS,
    MU_SET_INPUTS,
    MU_CREATED_OUTPUTS,
    MU_GET_OUTPUTS,
    MU_PROPERTY_OUTPUT,
    MU_PREDICTION
};

class VSMModule2;

class CKMultiuserManager : public CKBaseManager
{
public:
    CKMultiuserManager(CKContext *context);
    static CKMultiuserManager *GetManager(CKContext *context);
    virtual CKDWORD GetValidFunctionsMask();
    virtual CKERROR OnCKInit();
    virtual CKERROR OnCKEnd();
    virtual void SetConnection(int id, MUConnection *connection);
    MUConnection *GetConnection(CKBehavior *beh);
    virtual CKStateChunk *SaveData(CKFile *file);
    virtual CKERROR LoadData(CKStateChunk *chunk, CKFile *file);
    virtual CKERROR SetClasses(const XClassArray<MUClass> &classes);
    virtual const MUClass *GetClass(int id) const;
    const XClassArray<MUClass> &Classes() const { return m_Classes; }
    typedef CKERROR (*ClassEditor)(CKMultiuserManager *, CKBehavior *);
    ClassEditor m_ClassEditor;
    void SetPrediction(int type, const char *name, CKBehavior *beh);
    float m_PredictionPeriod;

private:
    VSMModule2 *m_Module;
    struct Entry
    {
        int id;
        MUConnection *connection;
    };
    XArray<Entry> m_Connections;
    XClassArray<MUClass> m_Classes;
};

MUConnection *MUGetConnection(const CKBehaviorContext &behcontext);
int MUFail(CKBehavior *beh, int output, int result = CKBR_GENERICERROR);
int MUSessionCommand(const CKBehaviorContext &behcontext, MUCommand command);
int MUUserEvent(const CKBehaviorContext &behcontext, MUEvent event);
int MUSend(const CKBehaviorContext &behcontext, CKBOOL array, CKBOOL list);
int MUWait(const CKBehaviorContext &behcontext, CKBOOL array);
int MUObserve(const CKBehaviorContext &behcontext, MUEvent event);
int MUObjectRequest(const CKBehaviorContext &behcontext, MUObjectAction action);
CKERROR MUClassSettings(const CKBehaviorContext &behcontext, MUClassBehavior action);
CKERROR MUStopListening(const CKBehaviorContext &behcontext);
CKERROR MURegisterTypes(CKContext *context);
CKERROR MUReleaseTypes(CKContext *context);
#endif
