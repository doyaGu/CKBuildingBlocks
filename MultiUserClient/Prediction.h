#ifndef MULTIUSERCLIENT_PREDICTION_H
#define MULTIUSERCLIENT_PREDICTION_H

#include "CKMultiuserManager.h"
#include "VNKMessageBuffer.h"

class MUPrediction
{
public:
    enum State
    {
        Empty,
        Moving,
        Stopped,
        Applied
    };
    MUPrediction();
    int Sample(const MUProperty &property, const VNKByteArray &data, MultiuserTime time, int periods);
    bool Receive(const MUProperty &property, int state, const VNKByteArray &data, MultiuserTime time,
                 MultiuserTime now);
    bool Evaluate(const MUProperty &property, MultiuserTime now, int periods, VNKByteArray &data);

private:
    struct Value
    {
        Value();
        float Component[4];
        VxVector Vector() const;
        VxQuaternion Quaternion() const;
        void Set(const VxVector &v);
        void Set(const VxQuaternion &q);
        void Read(const VNKByteArray &data);
    };

    void Push(const MUProperty &property, const Value &value, MultiuserTime time, float delay, bool local);
    bool Changed(const MUProperty &property, const Value &value) const;
    float Error(const MUProperty &property, const Value &value, float elapsed) const;
    int m_State, m_Count, m_Size, m_Periods, m_Wait;
    MultiuserTime m_Time, m_Frame, m_Start;
    float m_Interval;
    Value m_Previous, m_Current, m_Last, m_Rendered, m_From, m_Target;
    VxVector m_Velocity, m_Acceleration, m_FollowVelocity, m_FollowAcceleration;
};

class MUAnimationPrediction
{
public:
    MUAnimationPrediction();
    MUAnimationPrediction(CK_ID animation, MultiuserTime time, float fps, CK_ID next, float transition);
    CK_ID Advance(const MUPredictionSettings &settings, MultiuserTime now, int periods, float length, float &frame);
    bool Sample(CKCharacter *character, const MUPredictionSettings &settings, int periods, VNKByteArray &data);
    void Receive(CKCharacter *character, MultiuserTime time, const VNKByteArray &data);
    void Evaluate(CKCharacter *character, const MUPredictionSettings &settings, MultiuserTime now, int periods);

private:
    CK_ID m_Current, m_Next;
    int m_Wait;
    MultiuserTime m_Time;
    float m_FPS, m_Transition;
};
#endif
