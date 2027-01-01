#include "Prediction.h"

#include <float.h>
#include <math.h>

static float Elapsed(MultiuserTime end, MultiuserTime start)
{
    return (end.Periods - start.Periods) * 14400000.0f + (end.Milliseconds - start.Milliseconds);
}

static VxVector Position(const VxVector &start, const VxVector &velocity, const VxVector &acceleration, float t)
{
    return start + velocity * t + acceleration * 0.5f * t * t;
}

static VxVector Velocity(const VxVector &a, const VxVector &b, float interval)
{
    return (b - a) * (1.0f / interval);
}

static float Angle(float value)
{
    return acosf(value > 1.0f ? 1.0f : value < -1.0f ? -1.0f : value);
}

static float RotationAngle(const VxQuaternion &a, const VxQuaternion &b)
{
    return 2.0f * Angle(VxQuaternionInterpolationDot<float>(a, b));
}

MUPrediction::Value::Value()
{
    memset(Component, 0, sizeof(Component));
}
VxVector MUPrediction::Value::Vector() const
{
    return VxVector(Component[0], Component[1], Component[2]);
}
VxQuaternion MUPrediction::Value::Quaternion() const
{
    return VxQuaternion(Component[0], Component[1], Component[2], Component[3]);
}
void MUPrediction::Value::Set(const VxVector &v)
{
    Component[0] = v.x;
    Component[1] = v.y;
    Component[2] = v.z;
}
void MUPrediction::Value::Set(const VxQuaternion &q)
{
    Component[0] = q.x;
    Component[1] = q.y;
    Component[2] = q.z;
    Component[3] = q.w;
}
void MUPrediction::Value::Read(const VNKByteArray &data)
{
    if (!data.Size() || data.Size() > 16 || data.Size() % 4)
        throw VNKInvalidMessage();
    VNKMessageReader reader(data);
    for (int i = 0; i < data.Size() / 4; ++i)
        Component[i] = reader.Float();
}

MUPrediction::MUPrediction()
    : m_State(Empty), m_Count(0), m_Size(0), m_Periods(0), m_Wait(0), m_Interval(0), m_Velocity(0, 0, 0),
      m_Acceleration(0, 0, 0), m_FollowVelocity(0, 0, 0), m_FollowAcceleration(0, 0, 0)
{
    m_Time.Periods = 0;
    m_Time.Milliseconds = 0;
    m_Start = m_Frame = m_Time;
}

bool MUPrediction::Changed(const MUProperty &property, const Value &value) const
{
    float limit = property.Settings.Threshold;
    if (property.Type == CKPGUID_VECTOR)
        return (value.Vector() - m_Last.Vector()).Magnitude() > limit;
    if (property.Type == CKPGUID_QUATERNION)
        return RotationAngle(value.Quaternion(), m_Last.Quaternion()) > limit;
    for (int i = 0; i < m_Size; ++i)
        if (fabsf(value.Component[i] - m_Last.Component[i]) > limit)
            return true;
    return false;
}

float MUPrediction::Error(const MUProperty &property, const Value &value, float elapsed) const
{
    if (property.Type == CKPGUID_VECTOR)
    {
        VxVector expected = Position(m_Current.Vector(), m_Velocity, m_Acceleration, elapsed);
        float distance = m_Velocity.Magnitude() * elapsed;
        return distance != 0 ? (expected - value.Vector()).Magnitude() / distance : 1.0f;
    }
    float ratio = elapsed / m_Interval;
    if (property.Type == CKPGUID_QUATERNION)
    {
        VxQuaternion expected = Slerp(ratio, m_Current.Quaternion(), m_Target.Quaternion(), VXFLOAT_PRECISION_24);
        float distance = RotationAngle(m_Current.Quaternion(), m_Previous.Quaternion());
        return distance > 0 ? RotationAngle(expected, value.Quaternion()) / distance : 1.0f;
    }
    for (int i = 0; i < m_Size; ++i)
    {
        float expected = m_Current.Component[i] + ratio * (m_Target.Component[i] - m_Current.Component[i]);
        float distance = fabsf(m_Current.Component[i] - m_Previous.Component[i]);
        float error = fabsf(expected - value.Component[i]);
        if (!distance && !error)
            continue;
        float relative = distance ? error / distance : FLT_MAX;
        if (relative > property.Settings.ToleranceMin)
            return relative;
    }
    return 0;
}

int MUPrediction::Sample(const MUProperty &property, const VNKByteArray &data, MultiuserTime time, int periods)
{
    Value value;
    value.Read(data);
    m_Size = data.Size() / 4;
    const MUPredictionSettings &p = property.Settings;
    if (m_State == Empty)
    {
        if (property.Type == CKPGUID_QUATERNION)
            m_Last.Set(VxQuaternion());
        Push(property, value, time, 0, true);
        m_State = Stopped;
        return m_State;
    }
    m_Periods += periods;
    m_Wait += periods;
    int minimum = p.MinSend > 0 ? p.MinSend : 1;
    bool due = m_Periods >= minimum;
    m_Periods %= minimum;
    if (p.MaxSend > 0 && m_Wait >= p.MaxSend)
    {
        m_Wait = 0;
    }
    else if (!Changed(property, value))
    {
        if (m_State == Stopped)
            return Empty;
        m_Count = 0;
        m_State = Stopped;
        m_Last = m_Current = value;
        m_Time = time;
        return m_State;
    }
    else
    {
        m_Last = value;
        if (m_State == Moving && !due)
            return Empty;
        m_State = Moving;
        int samples = property.Type == CKPGUID_VECTOR ? 3 : 2;
        float elapsed = Elapsed(time, m_Time);
        if (m_Count >= samples && m_Interval != 0 && (p.ToleranceMin || p.ToleranceMax))
        {
            float error = Error(property, value, elapsed);
            if (error <= p.ToleranceMin)
                return Empty;
            if (error > p.ToleranceMax &&
                (p.ToleranceMax || (property.Type != CKPGUID_VECTOR && property.Type != CKPGUID_QUATERNION)))
            {
                m_Count = 0;
                m_State = Stopped;
            }
        }
    }
    Push(property, value, time, 0, true);
    return m_State;
}

void MUPrediction::Push(const MUProperty &property, const Value &value, MultiuserTime time, float delay, bool local)
{
    Value oldest = m_Previous;
    float previousInterval = m_Interval;
    m_Previous = m_Current;
    m_Current = value;
    m_Interval = Elapsed(time, m_Time);
    m_Time = time;
    if (!local && m_State == Stopped)
    {
        m_Count = 0;
        m_From = value;
        return;
    }
    int samples = property.Type == CKPGUID_VECTOR ? 3 : 2;
    bool warming = m_Count < samples;
    if (warming)
        ++m_Count;
    if (m_Count < samples || m_Interval == 0)
        return;
    m_Start = m_Frame;
    m_From = m_Rendered;
    float dt = m_Interval;
    float horizon = dt + delay;
    if (property.Type == CKPGUID_VECTOR)
    {
        VxVector a = oldest.Vector(), b = m_Previous.Vector(), c = value.Vector();
        VxVector back = a - b, forward = c - b;
        float angle;
        if (local)
        {
            // The sender tests the unnormalized dot product. An undefined
            // angle takes the quadratic branch, including sharp reversals.
            float dot = DotProduct(back, forward);
            angle = fabsf(dot) > 1.0f ? 3.14159265f : Angle(dot);
        }
        else
        {
            // A collapsed segment uses the same curves as straight motion.
            float left = back.Magnitude(), right = forward.Magnitude();
            angle = left && right ? Angle(DotProduct(back * (1.0f / left), forward * (1.0f / right))) : 3.14159265f;
        }
        if (!(local && warming) && angle >= property.Settings.MediumAngle && previousInterval > 0 &&
            previousInterval + dt != 0)
        {
            // Derivatives of the polynomial through a, b, c at the last sample.
            float span = previousInterval + dt;
            float inverse = 1.0f / (span * previousInterval);
            m_Velocity =
                a * (inverse * dt) - b * (1.0f / previousInterval + 1.0f / dt) + c * (1.0f / span + 1.0f / dt);
            m_Acceleration = a * (2.0f * inverse) - b * (2.0f / (previousInterval * dt)) + c * (2.0f / (span * dt));
            m_Target.Set(Position(c, m_Velocity, m_Acceleration, horizon));
        }
        else
        {
            m_Velocity = Velocity(b, c, dt);
            m_Acceleration = VxVector(0, 0, 0);
            m_Target.Set(c + m_Velocity * horizon);
        }
        if (local)
            return;
        VxVector from = m_From.Vector(), target = m_Target.Vector();
        if (angle > property.Settings.LargeAngle || horizon <= 0)
        {
            m_FollowVelocity = Velocity(from, target, dt);
            m_FollowAcceleration = VxVector(0, 0, 0);
        }
        else
        {
            // Correction starts at the last rendered position, with the previous
            // sample at -horizon and the predicted position at dt.
            float span = dt + horizon;
            float inverse = 1.0f / (span * dt);
            m_FollowVelocity = b * -dt * (1.0f / (span * horizon)) + from * (1.0f / horizon - 1.0f / dt) +
                               target * horizon * inverse;
            m_FollowAcceleration = b * 2.0f * (1.0f / (span * horizon)) - from * 2.0f * (1.0f / (horizon * dt)) +
                                   target * 2.0f * inverse;
        }
    }
    else if (property.Type == CKPGUID_QUATERNION)
    {
        m_Target.Set(Slerp(2.0f, m_Previous.Quaternion(), m_Current.Quaternion(), VXFLOAT_PRECISION_24));
    }
    else
    {
        for (int i = 0; i < m_Size; ++i)
            m_Target.Component[i] =
                value.Component[i] + (value.Component[i] - m_Previous.Component[i]) * (1.0f / dt) * horizon;
    }
}

bool MUPrediction::Receive(const MUProperty &property, int state, const VNKByteArray &data, MultiuserTime time,
                           MultiuserTime now)
{
    if (state != Moving && state != Stopped)
        throw VNKInvalidMessage();
    if (m_State != Empty && Elapsed(time, m_Time) < 0)
        return false;
    Value value;
    value.Read(data);
    m_Size = data.Size() / 4;
    m_Wait = 0;
    if (m_State == Empty)
        state = Stopped;
    m_State = state;
    Push(property, value, time, Elapsed(now, time), false);
    return true;
}

bool MUPrediction::Evaluate(const MUProperty &property, MultiuserTime now, int periods, VNKByteArray &data)
{
    m_Frame = now;
    if (m_State == Empty || m_State == Applied)
        return false;
    if (m_State == Stopped)
    {
        m_Rendered = m_Current;
        m_State = Applied;
    }
    else
    {
        m_Wait += periods;
        if (property.Settings.MaxWait > 0 && m_Wait >= property.Settings.MaxWait)
        {
            m_Count = 0;
            return false;
        }
        if (m_Count < (property.Type == CKPGUID_VECTOR ? 3 : 2) || m_Interval <= 0)
        {
            m_Rendered = m_Current;
            return false;
        }
        float t = Elapsed(now, m_Start) * property.Settings.FollowSpeed;
        if (property.Type == CKPGUID_VECTOR)
        {
            if (t > m_Interval)
            {
                t -= m_Interval;
                m_Rendered.Set(Position(m_Target.Vector(), m_Velocity, m_Acceleration, t));
            }
            else
            {
                m_Rendered.Set(Position(m_From.Vector(), m_FollowVelocity, m_FollowAcceleration, t));
            }
        }
        else
        {
            const Value &from = t > m_Interval ? m_Current : m_From;
            float ratio = t / m_Interval;
            if (property.Type == CKPGUID_QUATERNION)
                m_Rendered.Set(Slerp(ratio, from.Quaternion(), m_Target.Quaternion(), VXFLOAT_PRECISION_24));
            else
                for (int i = 0; i < m_Size; ++i)
                    m_Rendered.Component[i] =
                        from.Component[i] + (m_Target.Component[i] - from.Component[i]) * ratio;
        }
    }
    VNKMessageWriter w;
    for (int i = 0; i < m_Size; ++i)
        w.Float(m_Rendered.Component[i]);
    data = w.data;
    return true;
}

MUAnimationPrediction::MUAnimationPrediction() : m_Current(0), m_Next(0), m_Wait(0), m_FPS(0), m_Transition(0)
{
    m_Time.Periods = 0;
    m_Time.Milliseconds = 0;
}

MUAnimationPrediction::MUAnimationPrediction(CK_ID animation, MultiuserTime time, float fps, CK_ID next,
                                             float transition)
    : m_Current(animation), m_Next(next), m_Wait(0), m_Time(time), m_FPS(fps), m_Transition(transition)
{
}

static int AnimationIndex(CKCharacter *character, CKAnimation *animation)
{
    for (int i = 0; i < character->GetAnimationCount(); ++i)
        if (character->GetAnimation(i) == animation)
            return i;
    return -1;
}

bool MUAnimationPrediction::Sample(CKCharacter *character, const MUPredictionSettings &settings, int periods,
                                   VNKByteArray &data)
{
    CKAnimation *animation = character->GetActiveAnimation();
    CKAnimation *next =
        animation && animation == character->GetWarper() ? character->GetNextActiveAnimation() : NULL;
    CK_ID id = animation ? animation->GetID() : 0;
    CK_ID nextID = next ? next->GetID() : 0;
    m_Wait += periods;
    if (settings.MaxSend > 0 && m_Wait >= settings.MaxSend)
        m_Wait %= settings.MaxSend;
    else if (data.Size() && m_Current == id)
    {
        if (!animation || animation != character->GetWarper() || m_Next == nextID)
            return false;
        m_Next = nextID;
    }
    m_Current = id;
    VNKMessageWriter w;
    if (!animation)
        w.Word(0);
    else if (animation == character->GetWarper())
    {
        CKDWORD mode = 0;
        CKAnimation *from = NULL, *to = NULL;
        float start = 0, end = 0;
        character->GetWarperParameters(&mode, &from, &start, &to, &end);
        w.Word(32);
        w.Dword(mode);
        w.Dword(AnimationIndex(character, from));
        w.Float(start);
        w.Dword(AnimationIndex(character, to));
        w.Float(end);
        w.Float(animation->GetFrame());
        w.Float(animation->GetLength());
        w.Float(animation->GetLinkedFrameRate());
    }
    else
    {
        w.Word(12);
        w.Dword(AnimationIndex(character, animation));
        w.Float(animation->GetFrame());
        w.Float(animation->GetLinkedFrameRate());
    }
    data = w.data;
    return true;
}

static CKAnimation *AnimationAt(CKCharacter *character, int index)
{
    return index >= 0 && index < character->GetAnimationCount() ? character->GetAnimation(index) : NULL;
}

void MUAnimationPrediction::Receive(CKCharacter *character, MultiuserTime time, const VNKByteArray &data)
{
    VNKMessageReader r(data);
    int size = r.Word();
    if (r.Remaining() != size)
        throw VNKInvalidMessage();
    CK_ID next = 0;
    float transition = 0;
    CKAnimation *animation = NULL;
    float frame = 0;
    if (!size)
    {
        *this = MUAnimationPrediction();
        character->SetActiveAnimation(NULL);
        return;
    }
    if (size == 12)
    {
        animation = AnimationAt(character, (int)r.Dword());
        frame = r.Float();
    }
    else if (size == 32)
    {
        CKDWORD mode = r.Dword();
        int index = (int)r.Dword();
        CKAnimation *from = index == -1 ? character->GetWarper() : AnimationAt(character, index);
        float start = r.Float();
        CKAnimation *to = AnimationAt(character, (int)r.Dword());
        float end = r.Float();
        frame = r.Float();
        float length = r.Float();
        animation = character->GetWarper();
        if (!from || !to || !animation)
            return;
        from->SetFrame(start);
        next = to->GetID();
        transition = animation->CreateTransition(from, to, mode, length, end);
    }
    else
        throw VNKInvalidMessage();
    if (!animation)
        return;
    *this = MUAnimationPrediction(animation->GetID(), time, r.Float(), next, transition);
    if (!next)
        character->SetActiveAnimation(animation);
    animation->SetFrame(frame);
}

CK_ID MUAnimationPrediction::Advance(const MUPredictionSettings &settings, MultiuserTime now, int periods,
                                     float length, float &frame)
{
    if (!m_Current)
        return 0;
    m_Wait += periods;
    if (settings.MaxWait && m_Wait >= settings.MaxWait)
        return 0;
    float position = frame + Elapsed(now, m_Time) * m_FPS * 0.001f;
    if (!isfinite(position))
        return 0;
    if (position > length && length > 0)
    {
        // A modulo loses the rounding of each completed loop. For a large
        // time gap, skip equal rounded steps within one binary exponent.
        while (position > length)
        {
            float previous = position;
            position -= length;
            if (position == previous)
                return 0;
            if (position > 32.0f * length)
            {
                int exponent;
                frexpf(position, &exponent);
                float lower = ldexpf(0.5f, exponent);
                float step = position - (position - length);
                if (step == 0)
                    return 0;
                double loops = floor((double(position) - lower) / step) - 1.0;
                if (loops > 0)
                    position = float(position - loops * step);
            }
        }
        if (m_Next)
        {
            m_Current = m_Next;
            m_Next = 0;
            position += m_Transition;
        }
    }
    m_Time = now;
    frame = position;
    return m_Current;
}

static CKAnimation *FindAnimation(CKCharacter *character, CK_ID id)
{
    CKObject *object = id ? character->GetCKContext()->GetObject(id) : NULL;
    return object && CKIsChildClassOf(object->GetClassID(), CKCID_ANIMATION) ? (CKAnimation *)object : NULL;
}

void MUAnimationPrediction::Evaluate(CKCharacter *character, const MUPredictionSettings &settings,
                                     MultiuserTime now, int periods)
{
    CKAnimation *animation = FindAnimation(character, m_Current);
    if (!animation)
        return;
    float frame = animation->GetFrame();
    CK_ID id = Advance(settings, now, periods, animation->GetLength(), frame);
    if (!id)
        return;
    if (id != animation->GetID())
        animation = FindAnimation(character, id);
    if (animation)
        animation->SetFrame(frame);
}
