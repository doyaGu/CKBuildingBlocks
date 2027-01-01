#include "CKMultiuserManager.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static void Check(bool ok, const char *what)
{
    if (!ok)
    {
        fprintf(stderr, "Failed at %s\n", what);
        exit(1);
    }
}

class TestConnection : public MUConnection
{
  public:
    MUState state = MU_OUT;
    CKBOOL watching = FALSE, master = FALSE, listening = FALSE, available = FALSE;
    MUCommand command = MU_CREATE;
    MUAnswer answer = {};
    int started = 0, ended = 0, reads = 0, sent = 0, removed = -1, sessions = 0;
    XString userName;
    MUSession session;

    CKBOOL IsMaster() const override { return master; }
    MUState GetState() const override { return state; }
    CKBOOL WasRemoved() const override { return TRUE; }
    MultiuserTime GetTime() const override { return {3, 123.5f}; }
    int StartCommand(MUCommand id, CKBehavior *) override
    {
        ++started;
        command = id;
        return 0;
    }
    const MUAnswer *GetAnswer(MUCommand id) override
    {
        Check(id == command, "request id preserved");
        return &answer;
    }
    void EndCommand(MUCommand id, CKBehavior *) override
    {
        Check(id == command, "completed request id");
        ++ended;
    }
    CKBOOL ListSessions(CKBehavior *) override { return TRUE; }
    int GetSessionCount() const override { return sessions; }
    const MUSession *NextSession(CKBehavior *) override
    {
        Check(sessions > 0, "empty list must not advance");
        return &session;
    }
    void ReadSessionParameter(CKParameterOut *output) override
    {
        int value = 63;
        output->SetValue(&value);
    }
    void SetUserName(const char *name) override { userName = name; }
    void RemoveUser(int user) override { removed = user; }
    CKBOOL NextUser(MUEvent, int &id, XString &name) override
    {
        id = 42;
        name = "Guest";
        return available;
    }
    void Send(CKBehavior *, CKBOOL, CKBOOL) override { ++sent; }
    void Listen(CKBehavior *, int, CKBOOL start) override { listening = start; }
    CKBOOL ReadMessage(CKBehavior *, int, int index, CKBOOL) override
    {
        Check(listening && index == reads, "message cursor");
        ++reads;
        return index == 0;
    }
    CKBOOL Watch(CKBehavior *, MUEvent, CKBOOL start) override { watching = start; return TRUE; }
    void NextEvent(CKBehavior *, MUEvent) override {}
    CKBOOL ObjectCommand(CKBehavior *, MUObjectAction, CKBeObject *) override { return TRUE; }
    int ObjectStatus(CKBeObject *, int &) override { return 0; }
    int GetOwner(CKBeObject *, CKBOOL &self) override { self = TRUE; return 42; }
    void SetProperties(CKBehavior *, CKBeObject *) override {}
};

static CKContext *context;
static CKBeObject *owner;

static void Set(CKBehavior *beh, int index, void *data, int size = 0)
{
    CKParameterIn *in = beh->GetInputParameter(index);
    CKParameterLocal *p = context->CreateCKParameterLocal("Input", in->GetGUID());
    Check(p && p->SetValue(data, size) == CK_OK && in->SetDirectSource(p) == CK_OK, "bind input");
}

static CKBehavior *Block(CKGUID guid)
{
    CKBehavior *beh = (CKBehavior *)context->CreateObject(CKCID_BEHAVIOR);
    Check(beh && beh->InitFromGuid(guid) == CK_OK && beh->SetOwner(owner, FALSE) == CK_OK, "behavior");
    int id = 17;
    Set(beh, 0, &id);
    return beh;
}

static void Step(CKBehavior *beh, int input, int outputs, int code = CKBR_OK)
{
    CKBehaviorContext ctx = {};
    ctx.Context = context;
    ctx.Behavior = beh;
    ctx.DeltaTime = 500;
    for (int i = 0; i < beh->GetInputCount(); ++i)
        beh->ActivateInput(i, input == i);
    for (int i = 0; i < beh->GetOutputCount(); ++i)
        beh->ActivateOutput(i, FALSE);
    int result = beh->GetFunction()(ctx);
    int mask = 0;
    for (int i = 0; i < beh->GetOutputCount(); ++i)
        if (beh->IsOutputActive(i))
            mask |= 1 << i;
    if (result != code || mask != outputs)
        fprintf(stderr, "%s input %d returned %d, outputs %d\n", beh->GetName(), input, result, mask);
    Check(result == code && mask == outputs, "status and outputs");
    if (input >= 0)
        Check(!beh->IsInputActive(input), "input consumed");
}

static int Output(CKBehavior *beh, int index)
{
    int value = -1;
    beh->GetOutputParameterValue(index, &value);
    return value;
}

static void Sessions(TestConnection &c)
{
    CKBehavior *beh = Block(CKGUID(0x47D00915, 0x30B4050E));
    Step(beh, 0, 2, CKBR_ACTIVATENEXTFRAME);
    Step(beh, -1, 2, CKBR_ACTIVATENEXTFRAME);
    c.answer = {MU_SUCCESS, 0, 31, 8, 0};
    Step(beh, -1, 1);
    Check(Output(beh, 0) == 31 && Output(beh, 1) == 8 && !Output(beh, 2), "created session");

    beh = Block(CKGUID(0x3D3B500C, 0x0A9605EA));
    Step(beh, 0, 2, CKBR_ACTIVATENEXTFRAME);
    c.answer = {MU_FAILURE, 4, 0, 0, 0};
    Step(beh, -1, 4);
    Check(Output(beh, 1) == 4, "join error");
    Step(beh, 0, 2, CKBR_ACTIVATENEXTFRAME);
    beh->CreateOutputParameter("Extra", CKPGUID_INT);
    c.answer = {MU_SUCCESS, 0, 0, 0, 73};
    Step(beh, -1, 1, CKBR_GENERICERROR);
    Check(Output(beh, 0) == 73 && !Output(beh, 1), "joined session");
    Check(Output(beh, 2) == 63, "join extra field");
    c.state = MU_IN;
    Step(beh, 0, 4);
    Check(Output(beh, 1) == 5 && c.started == 3, "already joined");

    beh = Block(CKGUID(0x616377B3, 0x4B904D0C));
    Step(beh, 0, 2);
    Check(Output(beh, 0) == 7 && c.started == 3, "master required");
    c.master = TRUE;
    Step(beh, 0, 4, CKBR_ACTIVATENEXTFRAME);
    c.answer = {MU_FAILURE, 8, 0, 0, 0};
    Step(beh, -1, 2);
    Check(Output(beh, 0) == 12, "lock confirmation failed");

    beh = Block(CKGUID(0x65EC721A, 0x5EDA2A8C));
    for (int i = 0; i < 2; ++i)
    {
        c.master = i;
        Step(beh, 0, 4, CKBR_ACTIVATENEXTFRAME);
        Check(c.command == (i ? MU_LEAVE : MU_LEAVE_CLIENT), "leave command");
        c.master = !i;
        c.answer.State = MU_SUCCESS;
        Step(beh, -1, 1);
    }
    Check(c.started == c.ended, "answer released exactly once");
    CKBOOL wait = FALSE;
    beh->SetLocalParameterValue(1, &wait);
    beh->CallCallbackFunction(CKM_BEHAVIORSETTINGSEDITED);
    Check(beh->GetOutputCount() == 2, "nonblocking leave ports");
    Step(beh, 0, 1);
    c.state = MU_OUT;
    beh = Block(CKGUID(0x3FE2615A, 0x37911A60));
    Step(beh, 0, 2, CKBR_ACTIVATENEXTFRAME);
    c.sessions = -1;
    Step(beh, -1, 0, CKBR_ACTIVATENEXTFRAME);
    c.sessions = 0;
    Step(beh, -1, 1);
    Check(Output(beh, 0) == 0, "empty session list");
    c.sessions = 1;
    c.session.ID = 37;
    c.session.Users = 2;
    c.session.MaxPlayers = 2;
    c.session.Flags = 5;
    c.session.Name = "Room";
    c.session.Master = "Player";
    beh->CreateOutputParameter("Extra", CKPGUID_INT);
    Step(beh, -1, 8);
    Check(Output(beh, 0) == 1 && Output(beh, 1) == 37 && Output(beh, 6) && !Output(beh, 7) &&
          Output(beh, 8) && Output(beh, 9) == 63, "session flags and extra field");
}

static void UsersAndMessages(TestConnection &c)
{
    char name[] = "Player";
    CKBehavior *beh = Block(CKGUID(0x36194244, 0x75C95C4D));
    Set(beh, 1, name, sizeof(name));
    Step(beh, 0, 1);
    Check(!strcmp(c.userName.CStr(), name), "name before entering");
    beh = Block(CKGUID(0x2BB8314E, 0x4EA3163B));
    int user = 21;
    Set(beh, 1, &user);
    Step(beh, 0, 1);
    Check(c.removed == user, "remove forwarded");
    beh = Block(CKGUID(0x1C985A48, 0x34A16F1E));
    Step(beh, 0, 1);
    Check(!c.sent, "out of session send");
    c.state = MU_IN;
    Step(beh, 0, 1);
    Check(c.sent == 1, "send");
    beh = Block(CKGUID(0x39CA25D3, 0x14F14DC3));
    Step(beh, 0, 1, CKBR_GENERICERROR);
    Check(c.sent == 1, "missing destinations");

    const CKGUID events[] = {CKGUID(0x00B82492, 0x615E2604), CKGUID(0x589A6446, 0x44DA70A6),
                             CKGUID(0x082C43CC, 0x746721A3)};
    for (CKGUID id : events)
    {
        beh = Block(id);
        c.available = FALSE;
        Step(beh, 0, 0, CKBR_ACTIVATENEXTFRAME);
        c.available = TRUE;
        Step(beh, -1, 2);
        Check(Output(beh, 0) == 42, "user id");
        Step(beh, 1, 1);
    }
    const CKGUID waits[] = {CKGUID(0x24DF70AF, 0x47446657), CKGUID(0x00EA3EAE, 0x022D7E20)};
    for (CKGUID id : waits)
    {
        beh = Block(id);
        c.reads = 0;
        Step(beh, 0, 0);
        Check(c.listening && !c.reads, "listen without consuming");
        Step(beh, 2, 2);
        Step(beh, 2, 1);
        Check(!c.listening && c.reads == 2, "queue exhausted");
        Step(beh, 0, 0);
        Step(beh, 1, 0);
        Check(!c.listening, "stop listening");
        Step(beh, 0, 0);
        beh->CallCallbackFunction(CKM_BEHAVIORDEACTIVATESCRIPT);
        Check(!c.listening, "deactivate listener");
    }
}

static CKERROR EditClasses(CKMultiuserManager *manager, CKBehavior *)
{
    MUClass item;
    item.ID = 7;
    item.Name = "Player";
    item.ObjectType = CKPGUID_3DENTITY;
    MUProperty position = {"Position", CKPGUID_VECTOR, TRUE};
    MUProperty rotation = {"Rotation", CKPGUID_QUATERNION, TRUE};
    item.Properties.PushBack(position);
    item.Properties.PushBack(rotation);
    XClassArray<MUClass> classes;
    classes.PushBack(item);
    return manager->SetClasses(classes);
}

static void SelectClass(CKBehavior *beh, int type)
{
    beh->SetLocalParameterValue(0, &type);
    beh->CallCallbackFunction(CKM_BEHAVIORSETTINGSEDITED);
}

static void Classes(CKMultiuserManager *manager, TestConnection &c)
{
    CKBehavior *editor = (CKBehavior *)context->CreateObject(CKCID_BEHAVIOR);
    Check(editor->InitFromGuid(CKGUID(0x245C482D, 0x4FF6678C)) == CK_OK, "editor");
    manager->m_ClassEditor = EditClasses;
    editor->CallCallbackFunction(CKM_BEHAVIOREDITED);
    manager->m_ClassEditor = NULL;
    Check(manager->GetClass(7) && manager->GetClass(7)->Properties.Size() == 2, "class copied from host");

    CKBehavior *beh = Block(CKGUID(0x4C9D1539, 0x051C48D9));
    SelectClass(beh, 7);
    Check(beh->GetInputParameterCount() == 5 && beh->GetInputParameter(1)->GetGUID() == CKPGUID_3DENTITY &&
          beh->GetInputParameter(3)->GetGUID() == CKPGUID_VECTOR, "creation parameters");
    CK_ID object = owner->GetID();
    Set(beh, 1, &object);
    float timeout = 500;
    beh->SetLocalParameterValue(2, &timeout);
    Step(beh, 0, 1, CKBR_ACTIVATENEXTFRAME);
    Step(beh, -1, 0, CKBR_ACTIVATENEXTFRAME);
    Step(beh, -1, 4);
    SelectClass(beh, 99);
    int type = 0;
    beh->GetLocalParameterValue(0, &type);
    Check(type == -1 && beh->GetInputParameterCount() == 3 &&
          beh->GetInputParameter(1)->GetGUID() == CKPGUID_BEOBJECT, "invalid class cleared");

    beh = Block(CKGUID(0x6CC9154D, 0x6EA87FED));
    SelectClass(beh, 7);
    Check(beh->GetOutputParameterCount() == 2 && beh->GetOutputParameter(1)->GetGUID() == CKPGUID_QUATERNION,
          "property outputs");
    Set(beh, 1, &object);
    Step(beh, 0, 1, CKBR_ACTIVATENEXTFRAME);
    Check(c.watching, "watch object");
    beh->CallCallbackFunction(CKM_BEHAVIORDEACTIVATESCRIPT);
    Check(!c.watching, "stop watching");
    SelectClass(beh, -1);
    Check(!beh->GetOutputParameterCount(), "property outputs removed");

    beh = Block(CKGUID(0x4B9061E6, 0x151C07BF));
    SelectClass(beh, 7);
    Check(beh->IsOutputParameterEnabled(1) && beh->GetOutputParameter(1)->GetGUID() == CKPGUID_VECTOR,
          "first property fallback");
    SelectClass(beh, -1);
    Check(!beh->IsOutputParameterEnabled(1), "no property");

    beh = (CKBehavior *)context->CreateObject(CKCID_BEHAVIOR);
    Check(beh->InitFromGuid(CKGUID(0x413178B0, 0x7EBF56C3)) == CK_OK, "prediction");
    char position[] = "Position", rotation[] = "Rotation";
    beh->SetLocalParameterValue(1, position, sizeof(position));
    SelectClass(beh, 7);
    Check(beh->GetInputParameterCount() == 9 && beh->GetInputParameter(5)->GetGUID() == CKPGUID_ANGLE,
          "vector prediction");
    beh->SetLocalParameterValue(1, rotation, sizeof(rotation));
    SelectClass(beh, 7);
    Check(beh->GetInputParameterCount() == 7 && beh->GetInputParameter(2)->GetGUID() == CKPGUID_ANGLE,
          "quaternion prediction");
    SelectClass(beh, -1);
    Check(!beh->GetInputParameterCount(), "prediction removed");
}


int main(int argc, char **argv)
{
    Check(argc == 3 && CKStartUp() == CK_OK, "startup");
    for (int i = 1; i < argc; ++i)
        Check(CKGetPluginManager()->RegisterPlugin(argv[i]) == CK_OK, argv[i]);
    Check(CKCreateContext(&context, NULL, 0, 0) == CK_OK, "context");
    owner = (CKBeObject *)context->CreateObject(CKCID_3DOBJECT);
    CKMultiuserManager *manager = (CKMultiuserManager *)context->GetManagerByGuid(MULTIUSER_MANAGER_GUID);
    Check(owner && manager, "manager and owner");
    TestConnection connection;
    manager->SetConnection(17, &connection);
    Sessions(connection);
    UsersAndMessages(connection);
    Classes(manager, connection);
    manager->SetConnection(17, NULL);
    Step(Block(CKGUID(0x1C985A48, 0x34A16F1E)), 0, 1, CKBR_GENERICERROR);
    CKCloseContext(context);
    CKShutdown();
    return 0;
}
