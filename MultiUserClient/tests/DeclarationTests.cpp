#ifdef _WIN32
#include <windows.h>
#endif
#include "CKAll.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

static void Check(bool ok, const char *what)
{
    if (!ok)
    {
        fprintf(stderr, "Failed at %s\n", what);
        exit(2);
    }
}

static FILE *reference;
static void Match(const char *fmt, ...)
{
    char expected[2048], actual[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(actual, sizeof(actual), fmt, args);
    va_end(args);
    Check(fgets(expected, sizeof(expected), reference) != NULL, "catalog length");
    expected[strcspn(expected, "\r\n")] = 0;
    if (strcmp(expected, actual))
    {
        fprintf(stderr, "Expected [%s]\nObserved [%s]\n", expected, actual);
        exit(3);
    }
}

static const char *Text(const char *s) { return s ? s : ""; }

static void Parameters(char tag, CKPARAMETER_DESC **list, int n)
{
    for (int i = 0; i < n; ++i)
    {
        CKPARAMETER_DESC *d = list[i];
        Match("%c\t%s\t%08X-%08X\t%d\t%s", tag, Text(d->Name), d->Guid.d1, d->Guid.d2, d->Type,
              !d->DefaultValueString ? "<none>" : (*d->DefaultValueString ? d->DefaultValueString : "<empty>"));
        Check(!d->DefaultValueSize, "binary default");
    }
}

static void Catalog(const char *file, int count)
{
    reference = fopen(file, "rt");
    Check(reference != NULL, file);
    char guid[128];
    int n = 0;
    while (fgets(guid, sizeof(guid), reference))
    {
        unsigned a, b;
        Check(sscanf(guid, "%x-%x", &a, &b) == 2, "catalog GUID");
        CKGUID id(a, b);
        CKObjectDeclaration *d = CKGetObjectDeclarationFromGuid(id);
        CKBehaviorPrototype *p = CKGetPrototypeFromGuid(id);
        bool editorOnly = id == CKGUID(0x245C482D, 0x4FF6678C);
        Check(d && p && ((p->GetFunction() == NULL) == editorOnly), guid);
        CKGUID author = d->GetAuthorGuid();
        Match("%08X-%08X", author.d1, author.d2);
        Match("B\t%s\t%08X-%08X\t%d\t%d\t%s\t%s\t%s\t%d\t%d\t%d\t%s", Text(d->GetName()), a, b, d->GetVersion(),
              d->GetCompatibleClassId(), Text(d->GetCategory()), Text(d->GetDescription()), Text(p->GetName()),
              (int)p->GetFlags(), (int)p->GetBehaviorFlags(), p->GetBehaviorCallbackFct() != NULL,
              Text(d->GetAuthorName()));
        for (int j = 0; j < d->GetManagerNeededCount(); ++j)
        {
            CKGUID manager = d->GetManagerNeeded(j);
            Match("M\t%08X-%08X", manager.d1, manager.d2);
        }
        for (int j = 0; j < p->GetInputCount(); ++j)
            Match("I\t%s", p->GetInIOList()[j]->Name);
        for (int j = 0; j < p->GetOutputCount(); ++j)
            Match("O\t%s", p->GetOutIOList()[j]->Name);
        Parameters('i', p->GetInParameterList(), p->GetInParameterCount());
        Parameters('o', p->GetOutParameterList(), p->GetOutParameterCount());
        Parameters('l', p->GetLocalParameterList(), p->GetLocalParameterCount());
        ++n;
    }
    fclose(reference);
    Check(n == count && n > 0, "declaration count");
    printf("Verified %d declarations\n", n);
}

static CKContext *engine;
static void TestDisconnectedClient(CKBeObject *owner)
{
    struct TestCase
    {
        unsigned a, b;
        int input, code, inputs, outputs;
    };
    static const TestCase cases[] = {
        {0x47D00915, 0x30B4050E, 0, CKBR_GENERICERROR, 0, 4}, {0x3D3B500C, 0x0A9605EA, 0, CKBR_GENERICERROR, 0, 4},
        {0x65EC721A, 0x5EDA2A8C, 0, CKBR_GENERICERROR, 0, 2}, {0x0CD44E52, 0x639167C1, 0, CKBR_GENERICERROR, 0, 4},
        {0x0CD44E52, 0x639167C1, 1, CKBR_GENERICERROR, 0, 4}, {0x3FE2615A, 0x37911A60, 0, CKBR_GENERICERROR, 0, 4},
        {0x3FE2615A, 0x37911A60, 1, CKBR_GENERICERROR, 0, 4}, {0x36194244, 0x75C95C4D, 0, CKBR_GENERICERROR, 0, 1},
        {0x616377B3, 0x4B904D0C, 0, CKBR_GENERICERROR, 0, 2}, {0x32FE02F6, 0x03327E7C, 0, CKBR_GENERICERROR, 0, 2},
        {0x2BB8314E, 0x4EA3163B, 0, CKBR_GENERICERROR, 0, 1}, {0x00B82492, 0x615E2604, 0, CKBR_GENERICERROR, 0, 1},
        {0x00B82492, 0x615E2604, 1, CKBR_GENERICERROR, 0, 1}, {0x00B82492, 0x615E2604, 2, CKBR_GENERICERROR, 0, 1},
        {0x589A6446, 0x44DA70A6, 0, CKBR_GENERICERROR, 0, 1}, {0x589A6446, 0x44DA70A6, 1, CKBR_GENERICERROR, 0, 1},
        {0x589A6446, 0x44DA70A6, 2, CKBR_GENERICERROR, 0, 1}, {0x082C43CC, 0x746721A3, 0, CKBR_GENERICERROR, 0, 1},
        {0x082C43CC, 0x746721A3, 1, CKBR_GENERICERROR, 0, 1}, {0x082C43CC, 0x746721A3, 2, CKBR_GENERICERROR, 0, 1},
        {0x1C985A48, 0x34A16F1E, 0, CKBR_GENERICERROR, 0, 1}, {0x39CA25D3, 0x14F14DC3, 0, CKBR_GENERICERROR, 0, 1},
        {0x0D2A5943, 0x499E1E23, 0, CKBR_GENERICERROR, 0, 1}, {0x36026D85, 0x002A4B6F, 0, CKBR_GENERICERROR, 0, 1},
        {0x24DF70AF, 0x47446657, 0, CKBR_GENERICERROR, 0, 4}, {0x24DF70AF, 0x47446657, 1, CKBR_GENERICERROR, 0, 4},
        {0x24DF70AF, 0x47446657, 2, CKBR_GENERICERROR, 0, 4}, {0x00EA3EAE, 0x022D7E20, 0, CKBR_GENERICERROR, 0, 4},
        {0x00EA3EAE, 0x022D7E20, 1, CKBR_GENERICERROR, 0, 4}, {0x00EA3EAE, 0x022D7E20, 2, CKBR_GENERICERROR, 0, 4},
        {0x692306A2, 0x56160EEE, 0, CKBR_GENERICERROR, 0, 1}, {0x148E2DDA, 0x03D603B8, 0, CKBR_GENERICERROR, 1, 0},
        {0x148E2DDA, 0x03D603B8, 1, CKBR_GENERICERROR, 2, 0}, {0x148E2DDA, 0x03D603B8, 2, CKBR_GENERICERROR, 4, 0},
        {0x4C9D1539, 0x051C48D9, 0, CKBR_OK, 0, 5},           {0x6CC9154D, 0x6EA87FED, 0, CKBR_OK, 1, 0},
        {0x6CC9154D, 0x6EA87FED, 1, CKBR_OK, 2, 0},           {0x2618006E, 0x21B3779D, 0, CKBR_OK, 0, 1},
        {0x0B8B11A8, 0x081A32E0, 0, CKBR_OK, 0, 2},           {0x7EA91CA2, 0x6F9357C3, 0, CKBR_OK, 0, 5},
        {0x4EA237EB, 0x53D7674A, 0, CKBR_OK, 0, 2},           {0x68BC2BD6, 0x78650046, 0, CKBR_OK, 0, 2},
        {0x50132A5D, 0x7785008C, 0, CKBR_GENERICERROR, 1, 0}, {0x50132A5D, 0x7785008C, 1, CKBR_GENERICERROR, 2, 0},
        {0x50132A5D, 0x7785008C, 2, CKBR_GENERICERROR, 4, 0}, {0x4B9061E6, 0x151C07BF, 0, CKBR_OK, 1, 0},
        {0x4B9061E6, 0x151C07BF, 1, CKBR_OK, 2, 0},           {0x4B9061E6, 0x151C07BF, 2, CKBR_OK, 4, 0},
        {0x413178B0, 0x7EBF56C3, 0, CKBR_OK, 0, 1},           {0x2D25018B, 0x53054B6C, 0, CKBR_OK, 0, 4},
        {0x2E8C0774, 0x18C54A2C, 0, CKBR_OK, 1, 0},           {0x2E8C0774, 0x18C54A2C, 1, CKBR_OK, 2, 0},
        {0x46235F1B, 0x7D4D3862, 0, CKBR_OK, 0, 1},
    };
    CKBehaviorContext c;
    memset(&c, 0, sizeof(c));
    c.Context = engine;
    c.ParameterManager = engine->GetParameterManager();
    c.TimeManager = engine->GetTimeManager();
    c.DeltaTime = 16;
    CKBehavior *beh = NULL;
    for (int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i)
    {
        const TestCase &t = cases[i];
        if (t.input == 0)
        {
            CKGUID id(t.a, t.b);
            CKBehaviorPrototype *proto = CKGetPrototypeFromGuid(id);
            Check(proto != NULL, "multiplayer prototype");
            printf("Block %s\n", proto->GetName());
            beh = (CKBehavior *)engine->CreateObject(CKCID_BEHAVIOR, proto->GetName());
            Check(beh && beh->InitFromGuid(id) == CK_OK && beh->SetOwner(owner, FALSE) == CK_OK,
                  "multiplayer behavior");
            c.Behavior = beh;
        }
        for (int j = 0; j < beh->GetInputCount(); ++j)
            beh->ActivateInput(j, j == t.input);
        for (int j = 0; j < beh->GetOutputCount(); ++j)
            beh->ActivateOutput(j, FALSE);
        int ownerId = 73;
        if (t.a == 0x2D25018B)
            beh->SetOutputParameterValue(0, &ownerId);
        int result = beh->GetFunction()(c);
        if (t.a == 0x2D25018B)
        {
            ownerId = 0;
            beh->GetOutputParameterValue(0, &ownerId);
            Check(ownerId == 73, "disconnected query preserves owner");
        }
        int im = 0, om = 0;
        for (int j = 0; j < beh->GetInputCount(); ++j)
            if (beh->IsInputActive(j))
                im |= 1 << j;
        for (int j = 0; j < beh->GetOutputCount(); ++j)
            if (beh->IsOutputActive(j))
                om |= 1 << j;
        Check(result == t.code && im == t.inputs && om == t.outputs, "offline port masks and status");
        if (i == 0)
        {
            int error = 0;
            beh->GetOutputParameterValue(2, &error);
            Check(error == 12, "create session internal error");
        }
    }
    CKParameterLocal *time = engine->CreateCKParameterLocal("Session Time", CKGUID(0x1BB75BC0, 0x33D65818));
    Check(time != NULL, "time parameter");
    time->SetStringValue("1d 9h 2m 3s 4ms");
    struct
    {
        int periods;
        float ms;
    } value;
    time->GetValue(&value);
    Check(value.periods == 8 && value.ms == 3723004.f, "session time storage");
    char text[96] = {0};
    time->GetStringValue(text);
    Check(!strcmp(text, "1d 9h 2m 3s 4ms"), "session time formatting");
    time->SetStringValue("0d 4h 0m 0s 0ms");
    time->GetValue(&value);
    Check(value.periods == 0 && value.ms == 14400000.f, "four-hour endpoint");
    time->SetStringValue("0d 4h 0m 0s 1ms");
    time->GetValue(&value);
    Check(value.periods == 1 && value.ms == 1.f, "next period");
    time->SetStringValue("invalid");
    time->GetValue(&value);
    Check(!value.periods && !value.ms, "invalid session time");
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
    setvbuf(stdout, NULL, _IONBF, 0);
    Check(argc == 5, "render, module name, plugin and fixture");
    Check(CKStartUp() == CK_OK, "startup");
    CKPluginManager *pm = CKGetPluginManager();
    Check(pm->RegisterPlugin(argv[1]) == CK_OK, argv[1]);
    int before = CKGetPrototypeDeclarationCount();
    Check(pm->RegisterPlugin(argv[3]) == CK_OK, argv[3]);
    Catalog(argv[4], CKGetPrototypeDeclarationCount() - before);
    Check(CKCreateContext(&engine, NULL, 0, 0) == CK_OK && engine, "create context");
    if (!strcmp(argv[2], "MultiUserClient"))
    {
        CK3dEntity *owner = (CK3dEntity *)engine->CreateObject(CKCID_3DOBJECT, "Owner");
        Check(owner != NULL, "3D engine");
        TestDisconnectedClient(owner);
    }
    CKCloseContext(engine);
    CKShutdown();
    return 0;
}
