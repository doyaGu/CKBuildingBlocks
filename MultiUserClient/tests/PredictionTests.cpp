#include "Prediction.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

static void check(bool valid, const char *name)
{
    if (!valid)
    {
        fprintf(stderr, "Failure: %s\n", name);
        exit(1);
    }
}

static VNKByteArray value(float x, int size = 1)
{
    VNKMessageWriter w;
    if (size == 4)
    {
        w.Float(0);
        w.Float(0);
        w.Float(sinf(x));
        w.Float(cosf(x));
    }
    else
    {
        w.Float(x);
        for (int i = 1; i < size; ++i)
            w.Float(0);
    }
    return w.data;
}

static unsigned Bits(float value)
{
    unsigned bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

struct Frame
{
    int Send;
    bool Apply;
    unsigned Components[4];
};

// Frames from MultiUserClient at 11 ms intervals, including the clock rollover.
// Component-wise predictions use the corresponding prefix of the four-channel trace.
static const Frame Components[] = {{2, true, {0, 0, 0, 0x80000000u}},
                                   {0, false, {}},
                                   {0, false, {}},
                                   {1, false, {}},
                                   {0, false, {}},
                                   {0, false, {}},
                                   {0, true, {0x3f942a62u, 0x3fbb9ef4u, 0xbf8e08f0u, 0xbeb1cc78u}},
                                   {0, true, {0x3fb118f5u, 0x40140ecdu, 0xc0216e00u, 0xbed4845bu}},
                                   {0, true, {0x3fce0787u, 0x404a4e1eu, 0xc07bd78au, 0xbef73c3du}},
                                   {1, true, {0xbf7060aau, 0x401d49feu, 0xc02700cau, 0x3e903a01u}},
                                   {0, true, {0xc06f83b0u, 0x3fd78ae9u, 0xbf935c54u, 0x3f8fb56cu}},
                                   {0, true, {0xc0d1779au, 0x3f6903b0u, 0x3e9d23b0u, 0x3ffb5c55u}},
                                   {0, true, {0xbf716950u, 0x3fe02aeau, 0x3fee3900u, 0x3e90d8d0u}},
                                   {0, true, {0x402baba8u, 0x4012ea46u, 0x4037793bu, 0xbf4e012au}},
                                   {0, true, {0x40c9d8d2u, 0x4035bf18u, 0x4077d5f7u, 0xbff2375fu}},
                                   {0, true, {0x40d37d22u, 0x3fbe0907u, 0x4106acd3u, 0xbffdc959u}},
                                   {0, true, {0x40d6cd9du, 0x3f8268c0u, 0x411fabd8u, 0xc000e1c4u}},
                                   {0, true, {0x40da1e18u, 0x3f0d90f4u, 0x4138aaddu, 0xc002dedbu}}};
static const Frame Positions[] = {{2, true, {0, 0, 0}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {1, false, {}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {1, true, {0xbf864f28u, 0x3faca462u, 0xbf45f964u}},
                                  {0, true, {0xc08e38b2u, 0x3ed0b3ddu, 0x3f7fd8e8u}},
                                  {0, true, {0xc10b0674u, 0xbf44de1au, 0x404dce4cu}},
                                  {0, true, {0xc0a3bec5u, 0xbdc6bcb4u, 0x40802803u}},
                                  {0, true, {0xbfe8c2dau, 0x3f11fa11u, 0x40907e5bu}},
                                  {0, true, {0x40105ff8u, 0x3fb5c6b6u, 0x40a0d410u}},
                                  {0, true, {0xbf79dd28u, 0xbf849bacu, 0x412333b6u}},
                                  {0, true, {0xc0059148u, 0xbff0ad7eu, 0x413fa90au}},
                                  {0, true, {0xc04cab48u, 0xc02e5fa7u, 0x415c1e5du}}};
static const Frame Rotations[] = {{2, true, {0, 0, 0, 0x3f800000u}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {1, false, {}},
                                  {0, false, {}},
                                  {0, false, {}},
                                  {0, true, {0, 0, 0x3f430c5cu, 0x3f25cec4u}},
                                  {0, true, {0, 0, 0x3f4f290fu, 0x3f1666c2u}},
                                  {0, true, {0, 0, 0x3f5a0efau, 0x3f061d20u}},
                                  {1, true, {0, 0, 0x3f74804cu, 0x3e97b9d0u}},
                                  {0, true, {0, 0, 0x3f7feb18u, 0x3ccee6d0u}},
                                  {0, true, {0, 0, 0x3f780524u, 0xbe7dada6u}},
                                  {0, true, {0x3eaac785u, 0, 0x3f6b44afu, 0xbe572980u}},
                                  {0, true, {0x3f07fbd3u, 0, 0x3f545ac9u, 0xbe30a1e8u}},
                                  {0, true, {0x3f33fc04u, 0, 0x3f33250eu, 0xbe0189e1u}},
                                  {0, true, {0x3efefaefu, 0xbec5b872u, 0x3f1b1341u, 0xbef8ae72u}},
                                  {0, true, {0x3ec4c705u, 0xbefd7faau, 0x3f060f2fu, 0xbf13b5e1u}},
                                  {0, true, {0x3e82bafcu, 0xbf1595f2u, 0x3ed7660fu, 0xbf253121u}}};

static MultiuserTime Timestamp(int tick)
{
    if (tick < 120)
        return {0, 14399880.0f + tick};
    return {1, float(tick - 120)};
}

static void CheckFrames(CKGUID type, int count, const Frame *frames)
{
    const float positions[][3] = {{0, 0, 0}, {.5f, -1, 3}, {1.3f, 2, -2}, {-4.1f, 1, 0}, {5, 2.5f, 3}, {6, 1, 9}};
    const float rotations[][4] = {{0, 0, 0, 1}, {0, 0, .6f, .8f}, {0, 0, .8f, .6f},
                                  {0, 0, 1, 0}, {.6f, 0, .8f, 0}, {.5f, .5f, .5f, .5f}};
    MUProperty field;
    field.Name = "Value";
    field.Type = type;
    field.Predict = TRUE;
    field.Settings.MinSend = 3;
    field.Settings.MaxSend = 7;
    field.Settings.Threshold = .02f;
    field.Settings.FollowSpeed = .65f;
    field.Settings.MaxWait = 4;
    MUPrediction sender, receiver;
    int tick = 0;
    for (int i = 0; i < 6; ++i)
    {
        tick += 31 + i % 3 * 11;
        MultiuserTime stamp = Timestamp(tick);
        int arrival = tick + 3 + i % 4;
        VNKMessageWriter w;
        for (int c = 0; c < count; ++c)
        {
            if (type == CKPGUID_QUATERNION)
                w.Float(rotations[i][c]);
            else
                w.Float(c == 3 ? positions[i][0] * -.3f : positions[i][c]);
        }
        check(sender.Sample(field, w.data, stamp, 1) == frames[3 * i].Send, "send state");
        // Supply every sample independently of the sender's rate limit.
        check(receiver.Receive(field, i ? 1 : 2, w.data, stamp, Timestamp(arrival)), "ordered sample");
        for (int j = 0; j < 3; ++j)
        {
            VNKByteArray result;
            const Frame &expected = frames[3 * i + j];
            bool applied = receiver.Evaluate(field, Timestamp(arrival + j * 11), 1, result);
            check(applied == expected.Apply, "apply state");
            if (!applied)
                continue;
            VNKMessageReader r(result);
            for (int c = 0; c < count; ++c)
            {
                unsigned actual = Bits(r.Float());
                if (actual != expected.Components[c])
                {
                    fprintf(stderr, "Property %08x frame %d component %d expected %08x got %08x\n",
                            unsigned(type.d1), 3 * i + j, c, expected.Components[c], actual);
                    exit(1);
                }
            }
        }
    }
}

static void CheckReversal()
{
    MUProperty field;
    field.Name = "Position";
    field.Type = CKPGUID_VECTOR;
    field.Predict = TRUE;
    field.Settings.Threshold = .02f;
    field.Settings.ToleranceMin = .1f;
    const int states[] = {2, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 0};
    MUPrediction sender;
    for (int i = 0; i < 14; ++i)
    {
        float x = (i % 9) * 1.7f;
        VNKMessageWriter w;
        w.Float(x);
        w.Float(0);
        w.Float(x * .3f);
        check(sender.Sample(field, w.data, Timestamp(50 * (i + 1)), i % 5) == states[i], "direction reversal");
    }
}

static void CheckAnimation()
{
    const unsigned frames[5][16] = {
        {0x41200000u, 0x3f800000u, 0x40000000u, 0x40400000u, 0x40800000u, 0x40a00000u, 0x40c00000u, 0x40e00000u,
         0x41000000u, 0x41100000u, 0x41200000u, 0x3f800000u, 0x40000000u, 0x40400000u, 0x40800000u, 0x40a00000u},
        {0x3f8246a0u, 0x3f8d8d94u, 0x3f98d48cu, 0x3fa41b7cu, 0x3faf626cu, 0x3fbaa95cu, 0x3fc5f04cu, 0x3fd1373cu,
         0x3fdc7e2cu, 0x3fe7c518u, 0x3ff30c08u, 0x3ffe52f8u, 0x4004ccf4u, 0x400a706cu, 0x401013e4u, 0x4015b75cu},
        {0x3f8246a0u, 0x3f8d8d94u, 0x3f98d48cu, 0x3fa41b7cu, 0x3faf626cu, 0x3fbaa95cu, 0x3fc5f04cu, 0x3fc5f04cu,
         0x3fc5f04cu, 0x3fc5f04cu, 0x3fc5f04cu, 0x3fc5f04cu, 0x3fc5f04cu, 0x3fc5f04cu, 0x3fc5f04cu, 0x3fc5f04cu},
        {0x406df01du, 0x408b6364u, 0x409fcebau, 0x40b43a10u, 0x40c8a566u, 0x40dd10bcu, 0x40f17c10u, 0x4102f3b4u,
         0x3d94b000u, 0x3f35f0b0u, 0x3faca5b0u, 0x3ffe5308u, 0x40280030u, 0x4050d6dcu, 0x4079ad88u, 0x4091421au},
        {0x40040a54u, 0x3fd8d8acu, 0x3fa988acu, 0x3f749138u, 0x3f1611b8u, 0x3e5e3ee0u, 0x403caa54u, 0x40250a54u,
         0x400d6a54u, 0x3feb98a8u, 0x3fbc48acu, 0x3f8d08acu, 0x3f3b91b8u, 0x3eba1f70u, 0x40460a54u, 0x402e6a54u}};
    for (int mode = 0; mode < 5; ++mode)
    {
        MUPredictionSettings settings;
        if (mode == 2)
            settings.MaxWait = 8;
        MUAnimationPrediction animation(1, {0, 14399950.0f}, mode ? 29.97f : 10.0f, mode == 3 ? 2 : 0, 2.7f);
        float frame = mode ? 1.9f : 9.0f;
        float length = mode ? 3.1f : 10.0f;
        for (int i = 0; i < 16; ++i)
        {
            MultiuserTime now = {1, mode ? 23.5f + i * 313.25f : 50.0f + i * 100.0f};
            if (mode == 4)
                now.Milliseconds = 1000000.0f + i * 700000.0f;
            CK_ID id = animation.Advance(settings, now, 1, length, frame);
            check(id == (mode == 3 ? 2 : mode == 2 && i >= 7 ? 0 : 1), "animation state");
            check(Bits(frame) == frames[mode][i], "animation frame");
            if (id == 2)
                length = 8.75f;
        }
    }
}

int main()
{
    CheckFrames(CKPGUID_FLOAT, 1, Components);
    CheckFrames(CKPGUID_ANGLE, 1, Components);
    CheckFrames(CKPGUID_PERCENTAGE, 1, Components);
    CheckFrames(CKPGUID_2DVECTOR, 2, Components);
    CheckFrames(CKPGUID_EULERANGLES, 3, Components);
    CheckFrames(CKGUID(0x6B455D87, 0x7DC114C6), 3, Components);
    CheckFrames(CKPGUID_COLOR, 4, Components);
    CheckFrames(CKPGUID_RECT, 4, Components);
    CheckFrames(CKPGUID_VECTOR, 3, Positions);
    CheckFrames(CKPGUID_QUATERNION, 4, Rotations);
    CheckReversal();
    CheckAnimation();
    MUProperty field;
    field.Name = "Speed";
    field.Type = CKPGUID_FLOAT;
    field.Predict = TRUE;
    MUPredictionSettings &p = field.Settings;
    p.MinSend = 3;
    p.MaxSend = 6;
    p.Threshold = 0.1f;
    MUPrediction source;
    check(source.Sample(field, value(0), {0, 0}, 0) == 2, "initial value");
    check(source.Sample(field, value(0.05f), {0, 50}, 1) == 0, "below threshold");
    check(source.Sample(field, value(1), {0, 100}, 1) == 1, "start motion");
    check(source.Sample(field, value(2), {0, 150}, 1) == 1, "send interval");
    check(source.Sample(field, value(3), {0, 200}, 1) == 0, "minimum interval");
    check(source.Sample(field, value(3), {0, 250}, 1) == 2, "stop");
    check(source.Sample(field, value(3), {0, 300}, 1) == 2, "stationary refresh");
    p = MUPredictionSettings();
    p.ToleranceMin = 0.1f;
    p.ToleranceMax = 0.4f;
    MUPrediction local;
    local.Sample(field, value(0), {0, 0}, 0);
    local.Sample(field, value(1), {0, 50}, 1);
    local.Sample(field, value(2), {0, 100}, 1);
    check(!local.Sample(field, value(3.05f), {0, 150}, 1), "within tolerance");
    check(local.Sample(field, value(6), {0, 200}, 1) == 2, "discontinuity");

    p.MaxWait = 4;
    MUPrediction peer;
    VNKByteArray result;
    auto push = [&](float x, int size, MultiuserTime t, int state)
    {
        check(peer.Receive(field, state, value(x, size), t, t), "receive");
        return peer.Evaluate(field, t, 0, result);
    };
    check(push(0, 1, {0, 14399950}, 2), "snap");
    check(!push(1, 1, {1, 0}, 1), "first moving sample");
    check(push(2, 1, {1, 50}, 1), "second moving sample");
    check(!peer.Receive(field, 2, value(12), {0, 14399999}, {1, 50}), "stale packet");
    check(peer.Evaluate(field, {1, 75}, 1, result) && VNKMessageReader(result).Float() == 3.5f, "extrapolation");
    check(!peer.Evaluate(field, {1, 225}, 3, result), "maximum wait");
    check(push(9, 1, {1, 250}, 2) && VNKMessageReader(result).Float() == 9, "recovery");

    peer = MUPrediction();
    field.Type = CKPGUID_VECTOR;
    push(0, 3, {0, 0}, 2);
    push(1, 3, {0, 50}, 1);
    push(4, 3, {0, 100}, 1);
    check(push(9, 3, {0, 150}, 1), "accelerating vector");
    check(fabsf(VNKMessageReader(result).Float() - 16.0f) < 0.0001f, "quadratic target");
    // Beyond the target the original reuses the velocity at the last sample (6 per period).
    check(peer.Evaluate(field, {0, 200}, 1, result) && fabsf(VNKMessageReader(result).Float() - 23.0f) < 0.0001f,
          "quadratic extrapolation");

    peer = MUPrediction();
    field.Type = CKPGUID_QUATERNION;
    push(0, 4, {0, 0}, 2);
    push(0.2f, 4, {0, 50}, 1);
    check(push(0.4f, 4, {0, 100}, 1), "rotation");
    VNKMessageReader r(result);
    r.Read(8);
    check(fabsf(r.Float() - sinf(0.6f)) < 0.001f, "spherical interpolation");
}
