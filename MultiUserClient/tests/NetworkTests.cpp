#include "CKMultiuserManager.h"
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static void check(bool ok, const char *name)
{
    if (!ok)
    {
        fprintf(stderr, "Failure: %s\n", name);
        exit(2);
    }
}
static void set(CKBehavior *b, int i, void *p, int n = 0)
{
    auto in = b->GetInputParameter(i);
    check(in != NULL, "input");
    auto local = b->GetCKContext()->CreateCKParameterLocal("value", in->GetGUID());
    check(local && local->SetValue(p, n) == CK_OK && in->SetDirectSource(local) == CK_OK, "set parameter");
}
static int output(CKBehavior *b, int index)
{
    int v = 0;
    b->GetOutputParameterValue(index, &v);
    return v;
}
static void integer(CKBehavior *b, int i, int x)
{
    set(b, i, &x);
}
static void stringValue(CKBehavior *b, int i, const char *s)
{
    set(b, i, (void *)s, int(strlen(s) + 1));
}
static void object(CKBehavior *b, int i, CKObject *obj)
{
    CK_ID id = obj->GetID();
    set(b, i, &id);
}
static void selectClass(CKBehavior *b)
{
    int type = 0;
    b->SetLocalParameterValue(0, &type);
    b->CallCallbackFunction(CKM_BEHAVIORSETTINGSEDITED);
}
static CKBaseManager *embedded;
static bool remoteEmbedded, secured, rejected, wrongApplication, predicted;

struct Player
{
    CKContext *ctx = nullptr;
    CKBaseManager *net;
    CKMultiuserManager *mu;
    CK3dEntity *entity;
    int connection = 0, id = 0;
    Player()
    {
        check(CKCreateContext(&ctx, NULL, 0, 0) == CK_OK, "context");
        net = ctx->GetManagerByGuid(VSMANAGER_GUID);
        mu = (CKMultiuserManager *)ctx->GetManagerByGuid(MULTIUSER_MANAGER_GUID);
        entity = (CK3dEntity *)ctx->CreateObject(CKCID_3DOBJECT, "Peer");
        check(net && mu && entity, "managers");
        // This harness drives managers directly, including the reset before loading the composition.
        check(((CKBaseManager *)mu)->OnCKReset() == CK_OK, "reset multiuser manager");
        CKFile *file = ctx->CreateCKFile();
        CKStateChunk *chunk = CreateCKStateChunk(117, file);
        chunk->StartWrite();
        chunk->WriteIdentifier(117);
        chunk->WriteFloat(50.0f);
        chunk->WriteInt(1);
        chunk->WriteString("Actor");
        chunk->WriteByte(0);
        chunk->WriteGuid(CKPGUID_3DENTITY);
        chunk->WriteInt(4);
        const char *fields[] = {"World Position", "Score", "World Orientation", "Local Scale"};
        CKGUID types[] = {CKPGUID_VECTOR, CKPGUID_INT, CKPGUID_QUATERNION, CKPGUID_VECTOR};
        for (int i = 0; i < 4; ++i)
        {
            chunk->WriteString((char *)fields[i]);
            chunk->WriteGuid(types[i]);
            chunk->WriteInt(i == 1 ? 0 : 1);
            chunk->WriteInt(predicted && i != 1 ? 3 : 1);
            if (predicted && i != 1)
            {
                chunk->WriteInt(1);
                chunk->WriteInt(5);
                chunk->WriteFloat(0.001f);
                chunk->WriteFloat(0.1f);
                chunk->WriteFloat(0.3f);
                if (i != 2)
                {
                    chunk->WriteFloat(0.5f);
                    chunk->WriteFloat(1.2f);
                }
                chunk->WriteFloat(1.0f);
                chunk->WriteInt(6);
            }
        }
        chunk->CloseChunk();
        check(((CKBaseManager *)mu)->LoadData(chunk, file) == CK_OK, "load class");

        DeleteCKStateChunk(chunk);
        CKStateChunk *saved = ((CKBaseManager *)mu)->SaveData(file);
        check(saved != nullptr, "save class");
        saved->StartRead();
        check(saved->SeekIdentifier(117) && saved->ReadFloat() == 50.0f && saved->ReadInt() == 1,
              "saved class table");
        DeleteCKStateChunk(saved);
        ctx->DeleteCKFile(file);
    }
    ~Player() { CKCloseContext(ctx); }
    CKBehavior *block(unsigned a, unsigned d, bool bind = true)
    {
        auto b = (CKBehavior *)ctx->CreateObject(CKCID_BEHAVIOR);
        check(b->InitFromGuid(CKGUID(a, d)) == CK_OK && b->SetOwner(entity, FALSE) == CK_OK, "initialize block");
        if (bind)
            integer(b, 0, connection);
        return b;
    }
    void tick()
    {
        if (embedded)
            embedded->PreProcess();
        net->PreProcess();
        mu->PreProcess();
        mu->PostProcess();
        net->PostProcess();
    }
    int run(CKBehavior *b, bool start = true)
    {
        CKBehaviorContext c = {};
        c.Behavior = b;
        c.Context = ctx;
        c.DeltaTime = 2;
        c.TimeManager = ctx->GetTimeManager();
        c.ParameterManager = ctx->GetParameterManager();
        for (int i = 0; i < b->GetOutputCount(); ++i)
            b->ActivateOutput(i, FALSE);
        if (start)
            b->ActivateInput(0);
        return b->GetFunction()(c);
    }
    void wait(CKBehavior *b, int port, Player *other = nullptr)
    {
        int code = run(b);
        for (int i = 0; code == CKBR_ACTIVATENEXTFRAME && i < 2500; ++i)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            tick();
            if (other)
                other->tick();
            code = run(b, false);
        }
        if (!b->IsOutputActive(port))
        {
            fprintf(stderr, "Unexpected result %d, %s, active outputs", code, b->GetName());
            for (int i = 0; i < b->GetOutputCount(); ++i)
                if (b->IsOutputActive(i))
                    fprintf(stderr, " %d", i);
            fprintf(stderr, "\n");
            exit(3);
        }
    }
    void connect(const char *endpoint, const char *name)
    {
        auto hosts = (CKDataArray *)ctx->CreateObject(CKCID_DATAARRAY);
        hosts->InsertColumn(-1, CKARRAYTYPE_STRING, "Hosts");
        hosts->AddRow();
        hosts->SetElementValue(0, 0, (void *)endpoint);
        auto modules = (CKDataArray *)ctx->CreateObject(CKCID_DATAARRAY);
        modules->InsertColumn(-1, CKARRAYTYPE_PARAMETER, "Modules", CKGUID(0x296C5435, 0x228955C0));
        modules->AddRow();
        int key = 1;
        modules->SetElementValue(0, 0, &key);
        CKBehavior *b;
        if (embedded || remoteEmbedded)
        {
            b = block(0x20715D06, 0x19FB656C, false);
            stringValue(b, 0, endpoint);
        }
        else
        {
            b = secured ? block(0x57234C44, 0x06093CED, false) : block(0x5021277F, 0x0C7006AB, false);
            object(b, 0, hosts);
            object(b, 1, modules);
            if (secured)
            {
                unsigned app[4] = {1, 2, 3, wrongApplication ? 5u : 4u};
                set(b, 2, app, sizeof(app));
            }
            stringValue(b, secured ? 3 : 2, name);
            stringValue(b, secured ? 4 : 3, "");
        }
        if (rejected)
        {
            wait(b, 3);
            check(!output(b, 0) && !output(b, 4) && output(b, 3) == (wrongApplication ? 14 : 6), "secure failure");
            return;
        }
        wait(b, 0);
        connection = output(b, 0);
        id = output(b, 4);
        check(id && connection, "connected");
        b = block(0x36194244, 0x75C95C4D);
        stringValue(b, 1, name);
        run(b);
        printf("Connected %s as %d\n", name, id);
    }
    int create()
    {
        auto b = block(0x47D00915, 0x30B4050E);
        unsigned type[4] = {};
        set(b, 1, type, sizeof(type));
        stringValue(b, 2, "Room");
        integer(b, 3, embedded || remoteEmbedded ? 2 : 4);
        stringValue(b, 4, embedded || remoteEmbedded || secured ? "" : "TestRoom");
        if (secured)
        {
            CKBOOL longSession = TRUE;
            b->SetLocalParameterValue(0, &longSession);
        }
        wait(b, 0);
        printf("Created room %d\n", output(b, 0));
        return output(b, 0);
    }
};
template <class F> void until(Player &a, Player &b, F condition, const char *what)
{
    for (int i = 0; i < 1500; ++i)
    {
        a.tick();
        b.tick();
        if (condition())
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    check(false, what);
}
static void play(const char *endpoint)
{
    Player a;
    a.connect(endpoint, "Alice");
    if (rejected)
        return;
    int room = a.create();
    check(room > 0, "create session");
    auto lock = a.block(0x616377B3, 0x4B904D0C);
    a.wait(lock, 0);
    auto unlock = a.block(0x32FE02F6, 0x03327E7C);
    a.wait(unlock, 0);
    Player b;
    b.connect(endpoint, "Bob");
    auto list = b.block(0x3FE2615A, 0x37911A60);
    unsigned type[4] = {};
    set(list, 1, type, sizeof(type));
    for (int i = 2; i < 5; ++i)
        integer(list, i, 1);
    b.wait(list, 3, &a);
    check(output(list, 1) == room, "session discovery");
    auto join = b.block(0x3D3B500C, 0x0A9605EA);
    integer(join, 1, room);
    if (!embedded && !remoteEmbedded && !secured)
    {
        stringValue(join, 2, "OtherRoom");
        b.wait(join, 2);
        check(output(join, 1) == 4, "invalid session password");
        stringValue(join, 2, "TestRoom");
    }
    else
        stringValue(join, 2, "");
    b.wait(join, 0);
    check(output(join, 0) == a.id, "join master");
    printf("Joined\n");
    auto incoming = a.block(0x00B82492, 0x615E2604);
    a.wait(incoming, 1, &b);
    check(output(incoming, 0) == b.id, "new user");
    int sent = a.ctx->GetMessageManager()->AddMessageType("Test");
    int received = b.ctx->GetMessageManager()->AddMessageType("Test");
    auto listen = b.block(0x24DF70AF, 0x47446657);
    integer(listen, 1, received);
    listen->CreateOutputParameter("Payload", CKPGUID_INT);
    b.run(listen);
    auto send = a.block(0x1C985A48, 0x34A16F1E);
    integer(send, 1, sent);
    integer(send, 2, b.id);
    send->CreateInputParameter("Payload", CKPGUID_INT);
    integer(send, 3, 731);
    a.run(send);
    until(a, b, [&] { return listen->IsOutputActive(1); }, "network message");
    check(output(listen, 0) == a.id && output(listen, 2) == 731, "message sender and payload");
    printf("Message received\n");
    auto sourceArray = (CKDataArray *)a.ctx->CreateObject(CKCID_DATAARRAY);
    auto targetArray = (CKDataArray *)b.ctx->CreateObject(CKCID_DATAARRAY);
    sourceArray->InsertColumn(-1, CKARRAYTYPE_INT, "ID");
    sourceArray->InsertColumn(-1, CKARRAYTYPE_STRING, "Name");
    targetArray->InsertColumn(-1, CKARRAYTYPE_INT, "ID");
    targetArray->InsertColumn(-1, CKARRAYTYPE_STRING, "Name");
    sourceArray->AddRow();
    int value = 314;
    sourceArray->SetElementValue(0, 0, &value);
    sourceArray->SetElementValue(0, 1, (void *)"Test row");
    auto receiveArray = b.block(0x00EA3EAE, 0x022D7E20);
    integer(receiveArray, 1, b.ctx->GetMessageManager()->AddMessageType("Table"));
    object(receiveArray, 2, targetArray);
    integer(receiveArray, 3, 0);
    integer(receiveArray, 4, 0);
    b.run(receiveArray);
    auto sendArray = a.block(0x0D2A5943, 0x499E1E23);
    integer(sendArray, 1, a.ctx->GetMessageManager()->AddMessageType("Table"));
    integer(sendArray, 2, b.id);
    object(sendArray, 3, sourceArray);
    integer(sendArray, 4, 0);
    integer(sendArray, 5, -1);
    integer(sendArray, 6, 0);
    integer(sendArray, 7, -1);
    a.run(sendArray);
    until(a, b, [&] { return receiveArray->IsOutputActive(1); }, "network array");
    check(targetArray->GetRowCount() == 1, "array row count");
    char *label = NULL;
    int number = 0;
    targetArray->GetElementValue(0, 0, &number);
    targetArray->GetElementValue(0, 1, &label);
    check(number == value && label && !strcmp(label, "Test row"), "array values");
    printf("Array received\n");
    auto clock = b.block(0x692306A2, 0x56160EEE);
    MultiuserTime time = {};
    until(
        a, b,
        [&]
        {
            b.run(clock);
            clock->GetOutputParameterValue(0, &time);
            return time.Periods == 0 && time.Milliseconds > 0;
        },
        "running session clock");
    auto destroyed = a.block(0x50132A5D, 0x7785008C);
    a.run(destroyed);
    check(destroyed->IsOutputActive(0), "subscribe to destruction");
    auto created = b.block(0x148E2DDA, 0x03D603B8);
    selectClass(created);
    b.run(created);
    auto make = a.block(0x4C9D1539, 0x051C48D9);
    selectClass(make);
    object(make, 1, a.entity);
    stringValue(make, 2, "Actor1");
    check(make->GetInputParameterCount() == 4 && created->GetOutputParameterCount() == 5, "user property ports");
    integer(make, 3, 81);
    VxVector v(1, 2, 3);
    a.entity->SetPosition(&v);
    a.wait(make, 1, &b);
    int id = output(make, 0);
    until(a, b, [&] { return created->IsOutputActive(2); }, "distributed object creation");
    check(id && output(created, 2) == id && output(created, 3) == a.id && output(created, 4) == 81,
          "object parameters");
    auto bind = b.block(0x0B8B11A8, 0x081A32E0);
    integer(bind, 1, id);
    object(bind, 2, b.entity);
    b.run(bind);
    check(bind->IsOutputActive(0), "bind object");
    VxVector got;
    b.entity->GetPosition(&got);
    check(got.x == 1 && got.z == 3, "initial transform");
    v.x = 9;
    a.entity->SetPosition(&v);
    until(
        a, b,
        [&]
        {
            b.entity->GetPosition(&got);
            return got.x == 9;
        },
        "replicate position");
    VxQuaternion orientation;
    orientation.x = orientation.y = orientation.w = 0.0f;
    orientation.z = 1.0f;
    VxVector scale(2, 3, 4);
    a.entity->SetQuaternion(&orientation);
    a.entity->SetScale(&scale);
    until(
        a, b,
        [&]
        {
            VxQuaternion current;
            b.entity->GetQuaternion(&current);
            b.entity->GetScale(&got);
            return (current.z > 0.999f || current.z < -0.999f) && got.x == 2 && got.y == 3 && got.z == 4;
        },
        "replicate orientation and scale");
    if (predicted)
    {
        bool interpolated = false;
        for (int frame = 0; frame < 80; ++frame)
        {
            v.x = 10.0f + frame;
            v.z = 3.0f + 0.003f * frame * frame;
            a.entity->SetPosition(&v);
            a.tick();
            b.tick();
            b.entity->GetPosition(&got);
            check(got.x >= 0 && got.x < 160 && got.z >= 0 && got.z < 100, "bounded motion");
            if (got.x > 10.0f && got.x != (int)got.x)
                interpolated = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        until(
            a, b,
            [&]
            {
                b.entity->GetPosition(&got);
                return got.x == v.x && got.z == v.z;
            },
            "final prediction sample");
        check(interpolated, "intermediate prediction sample");
        printf("Continuous motion passed\n");
    }
    auto props = b.block(0x6CC9154D, 0x6EA87FED);
    selectClass(props);
    object(props, 1, b.entity);
    b.run(props);
    auto update = a.block(0x2618006E, 0x21B3779D);
    selectClass(update);
    object(update, 1, a.entity);
    integer(update, 2, 99);
    a.run(update);
    until(a, b, [&] { return output(props, 0) == 99; }, "replicate property");
    auto drop = a.block(0x4EA237EB, 0x53D7674A);
    object(drop, 1, a.entity);
    a.run(drop);
    auto getOwner = b.block(0x2D25018B, 0x53054B6C);
    object(getOwner, 1, b.entity);
    until(
        a, b,
        [&]
        {
            b.run(getOwner);
            return getOwner->IsOutputActive(2);
        },
        "release ownership");
    auto take = b.block(0x7EA91CA2, 0x6F9357C3);
    object(take, 1, b.entity);
    b.wait(take, 1, &a);
    v.y = 11;
    b.entity->SetPosition(&v);
    until(
        a, b,
        [&]
        {
            a.entity->GetPosition(&got);
            return got.y == 11;
        },
        "reverse replication");
    auto destroy = b.block(0x68BC2BD6, 0x78650046);
    object(destroy, 1, b.entity);
    b.run(destroy);
    check(destroy->IsOutputActive(0), "destroy command");
    until(a, b, [&] { return destroyed->IsOutputActive(2); }, "destruction event");
    check(output(destroyed, 1) == id, "destroyed id");
    printf("Object lifecycle passed\n");
    auto leave = b.block(0x65EC721A, 0x5EDA2A8C);
    b.wait(leave, 1);
    check(output(leave, 0) == 12, "pending answer cleared during session teardown");
    auto outgoing = a.block(0x589A6446, 0x44DA70A6);
    a.wait(outgoing, 1, &b);
    check(output(outgoing, 0) == b.id, "outgoing user");
    auto disconnect = a.block(0x5C5D0EE8, 0x6A9004D6);
    a.run(disconnect);
    auto state = a.block(0x34F01872, 0x10C14C07);
    a.run(state);
    check(state->IsOutputActive(1), "disconnected");
}

static void playEmbedded()
{
    Player host;
    embedded = host.ctx->GetManagerByGuid(CKGUID(0x26A0693B, 0x491E21E7));
    check(embedded != nullptr, "embedded manager");
    auto interfaces = host.block(0x70DB7142, 0x378F10A1, false);
    auto array = (CKDataArray *)host.ctx->CreateObject(CKCID_DATAARRAY);
    array->InsertColumn(-1, CKARRAYTYPE_STRING, "IP");
    array->InsertColumn(-1, CKARRAYTYPE_STRING, "Name");
    array->InsertColumn(-1, CKARRAYTYPE_PARAMETER, "Up", CKPGUID_BOOL);
    array->InsertColumn(-1, CKARRAYTYPE_PARAMETER, "Loopback", CKPGUID_BOOL);
    object(interfaces, 0, array);
    host.wait(interfaces, 0);
    check(array->GetRowCount() > 0, "IPv4 interfaces");
    auto state = host.block(0x598F4E50, 0x694A6B9B, false);
    host.wait(state, 1);
    auto start = host.block(0x23ED233A, 0x0E0A09AF, false);
    stringValue(start, 0, "127.0.0.1");
    integer(start, 1, 0);
    integer(start, 2, 2);
    host.wait(start, 0);
    check(output(start, 1) == 2, "client limit");
    host.wait(state, 0);
    const char *address = (const char *)start->GetOutputParameter(0)->GetReadDataPtr();
    check(address && strstr(address, "127.0.0.1:") == address, "server address");
    play(address);
    auto stop = host.block(0x72AC2009, 0x40627DDE, false);
    host.wait(stop, 0);
    host.wait(state, 1);
    embedded = nullptr;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    remoteEmbedded = argc == 7 && (!strcmp(argv[5], "remote") || !strcmp(argv[5], "remote-predict"));
    check((argc == 5 || argc == 6 || remoteEmbedded) && CKStartUp() == CK_OK, "start");
    bool local = argc == 6 && !strcmp(argv[5], "embedded");
    for (int i = 1; i <= (local || remoteEmbedded ? 4 : 3); ++i)
        check(CKGetPluginManager()->RegisterPlugin(argv[i]) == CK_OK, argv[i]);
    predicted =
        (argc == 6 && !strcmp(argv[5], "predict")) || (remoteEmbedded && !strcmp(argv[5], "remote-predict"));
    secured = argc == 6 && !local && !predicted;
    wrongApplication = secured && !strcmp(argv[5], "wrong-app");
    rejected = wrongApplication || (secured && !strcmp(argv[5], "reject"));
    if (local)
        playEmbedded();
    else
        play(remoteEmbedded ? argv[6] : argv[4]);
    CKShutdown();
    return 0;
}
