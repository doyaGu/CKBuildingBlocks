#ifndef MULTIUSERCLIENT_MULTIUSERCONNECTION_H
#define MULTIUSERCLIENT_MULTIUSERCONNECTION_H

#include "CKMultiuserManager.h"
#include "VSManager2.h"
#include "Prediction.h"
#include <algorithm>
#include "VxTimeProfiler.h"
#include <cmath>
#include "XNHashTable.h"

struct MUDistributedObject
{
    MUDistributedObject() : type(0), id(0), owner(0), ObjectID(0)
    {
        stamp.Periods = 0;
        stamp.Milliseconds = 0;
    }
    uint16_t type, id, owner;
    CK_ID ObjectID;
    XString name;
    MultiuserTime stamp;
    XClassArray<VNKByteArray> fields;
    XClassArray<MUPrediction> predictions;
    MUAnimationPrediction animation;
};

struct MUSessionEntry : MUSession
{
    VNKByteArray extra;
};

struct MUMessage
{
    int sender;
    CKBOOL priv;
    VNKByteArray payload;
};

struct MUUser
{
    int ID;
    XString Name;
};

struct MUListener
{
    MUEvent event;
    XClassArray<MUDistributedObject> queue;
};

class MultiuserConnection : public MUConnection, public VSMModuleConnection2
{
public:
    MultiuserConnection(CKContext *c, CKMultiuserManager &m, VSMConnection2 &connection, uint8_t number);
    virtual void Release();
    virtual void Process();
    virtual void Receive(uint16_t code, const VNKByteArray &data);
    virtual CKBOOL IsMaster() const;
    virtual MUState GetState() const;
    virtual CKBOOL WasRemoved() const;
    virtual MultiuserTime GetTime() const;
    virtual int StartCommand(MUCommand cmd, CKBehavior *b);
    virtual const MUAnswer *GetAnswer(MUCommand cmd);
    virtual void EndCommand(MUCommand cmd, CKBehavior *);
    virtual CKBOOL ListSessions(CKBehavior *b);
    virtual int GetSessionCount() const;
    virtual const MUSession *NextSession(CKBehavior *);
    virtual void ReadSessionParameter(CKParameterOut *out);
    virtual void SetUserName(const char *name);
    virtual void RemoveUser(int id);
    virtual CKBOOL NextUser(MUEvent event, int &id, XString &name);
    virtual void Send(CKBehavior *b, CKBOOL array, CKBOOL list);
    virtual void Listen(CKBehavior *b, int message, CKBOOL on);
    virtual CKBOOL ReadMessage(CKBehavior *b, int, int index, CKBOOL array);
    virtual CKBOOL Watch(CKBehavior *b, MUEvent ev, CKBOOL on);
    virtual void NextEvent(CKBehavior *b, MUEvent ev);
    virtual CKBOOL ObjectCommand(CKBehavior *b, MUObjectAction action, CKBeObject *obj);
    virtual int ObjectStatus(CKBeObject *obj, int &id);
    virtual int GetOwner(CKBeObject *obj, CKBOOL &localOwner);
    virtual void SetProperties(CKBehavior *b, CKBeObject *obj);

private:
    static int ReadInput(CKBehavior *b, int index, int v = 0);
    static int ReadLocal(CKBehavior *b, int index, int v = 0);
    static XString ReadStringInput(CKBehavior *b, int i);
    static void SetIntegerOutput(CKBehavior *b, int index, int x);
    static void SetStringOutput(CKBehavior *b, int index, const XString &s);
    static void ActivateListener(CKBehavior *b, int port);
    static CKParameter *GetSource(CKBehavior *b, int index);
    static int GetValueSize(CKContext *context, CKGUID type);
    static void WriteWords(VNKMessageWriter &w, const void *data, int size);
    static VNKByteArray ReadWords(VNKMessageReader &r, int size);
    static void WriteParameter(VNKMessageWriter &w, CKParameter *p);
    static void ReadParameter(VNKMessageReader &r, CKParameter *p);
    static void WriteArray(VNKMessageWriter &w, CKBehavior *b);
    static void ReadArray(VNKMessageReader &r, CKBehavior *b);

    typedef XNHashTable<MUAnswer, int> AnswersTable;
    typedef XNHashTable<uint16_t, XString> MessageIDsTable;
    typedef XNHashTable<XString, uint16_t> MessagesTable;
    typedef XNHashTable<XString, CK_ID> ListenersTable;
    typedef XNHashTable<int, uint16_t> ClassesTable;
    typedef XNHashTable<int, CK_ID> StatusTable;
    typedef XNHashTable<MUListener, CK_ID> WatchesTable;
    typedef XNHashTable<MUDistributedObject, uint16_t> ObjectsTable;
    typedef XNHashTable<XClassArray<MUMessage>, CK_ID> InboxTable;

    CKContext *m_Context;
    CKMultiuserManager &m_Manager;
    VSMConnection2 &m_Link;
    uint8_t m_Module;
    MUState m_State;
    uint16_t m_Self, m_Master, m_Ticket;
    bool m_Removed, m_Listing, m_LongSession;
    XString m_User;
    AnswersTable m_Answers;
    XClassArray<MUSessionEntry> m_Sessions;
    int m_Cursor;
    size_t m_ExtraOffset;
    VNKByteArray m_Extra;
    XClassArray<MUUser> m_Users[3];
    MessageIDsTable m_MessageIDs;
    MessagesTable m_Messages;
    InboxTable m_Inbox;
    ListenersTable m_Listeners;
    ClassesTable m_Classes;
    ObjectsTable m_Objects, m_Pending;
    StatusTable m_Status;
    WatchesTable m_Watches;
    struct ClockSample
    {
        float RoundTrip;
        double Offset;
    };
    ClockSample m_Samples[10];
    int m_SampleCount;
    float m_RequestTime;
    bool m_Synchronized;
    void RequestTime();
    void ReceiveTime(VNKMessageReader &r);
    MultiuserTime m_SessionTime;
    mutable VxTimeProfiler m_Start;
    VxTimeProfiler m_LastUpdate;
    float m_Remainder;

    bool SendMessageBuffer(uint16_t code, const VNKMessageWriter &w = VNKMessageWriter(), bool reliable = true)
    {
        return m_Link.Send(m_Module, code, w.data, reliable);
    }
    CKBeObject *GetBoundObject(const MUDistributedObject &e) const;
    MUDistributedObject *FindObject(CKBeObject *o);
    const MUClass *GetObjectClass(uint16_t type) const;
    void ResetSession();
    void WriteTime(VNKMessageWriter &w);
    MultiuserTime ReadTime(VNKMessageReader &r, bool extended);
    void WriteClass(VNKMessageWriter &w, const MUClass &item);
    void ReadClassTable(VNKMessageReader &r);
    void CompleteCommand(int cmd, int error = 0);
    void EnterSession(VNKMessageReader &r, bool created);
    void UserEvent(uint16_t id, const char *name, MUEvent event);
    void ReceiveSessions(VNKMessageReader &r);
    void ReceiveMessage(VNKMessageReader &r);
    bool ReadPayload(CKBehavior *b, int i, bool array);
    static bool Is3dEntity(CKBeObject *obj);
    int GetPropertySize(const MUProperty &field) const;
    VNKByteArray GetPropertyValue(const MUProperty &field, CKBeObject *object, CKParameter *p);
    void ApplyTransform(MUDistributedObject &e, uint32_t mask);
    void SetPropertyOutputs(CKBehavior *b, const MUDistributedObject &e, int offset);
    void ActivateEvent(CKBehavior *b, MUEvent ev, const MUDistributedObject &e);
    void Notify(MUEvent event, const MUDistributedObject &e, uint32_t mask = ~0u);
    uint32_t ReadFields(MUDistributedObject &e, VNKMessageReader &r, uint32_t mask);
    void ReceiveObjectMessage(uint16_t code, VNKMessageReader &r);
    void UpdateObject(MUDistributedObject &e, CKBehavior *b, int periods = 0);
    void PredictObject(MUDistributedObject &e, int periods);
};

#endif
