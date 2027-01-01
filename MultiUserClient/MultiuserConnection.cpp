#include "CKAll.h"

#include "MultiuserConnection.h"

void MultiuserConnection::WriteTime(VNKMessageWriter &w)
{
    MultiuserTime t = GetTime();
    if (m_LongSession)
    {
        w.Dword(t.Periods);
        w.Float(t.Milliseconds);
    }
    else
        w.Float(t.Periods * 14400000.0f + t.Milliseconds);
}

MultiuserTime MultiuserConnection::ReadTime(VNKMessageReader &r, bool extended)
{
    if (extended)
    {
        MultiuserTime time = {(int)r.Dword(), r.Float()};
        if (time.Periods < 0 || time.Periods >= 10000 || !(time.Milliseconds >= 0 && time.Milliseconds <= 14400000))
            throw VNKInvalidMessage();
        return time;
    }
    float ms = r.Float();
    if (!(ms >= 0 && ms < 144000000000.0f))
        throw VNKInvalidMessage();
    int periods = (int)(ms / 14400000.0f);
    MultiuserTime value = {periods, ms - periods * 14400000.0f};
    return value;
}

MultiuserConnection::MultiuserConnection(CKContext *c, CKMultiuserManager &m, VSMConnection2 &connection,
                                         uint8_t number)
    : m_Context(c), m_Manager(m), m_Link(connection), m_Module(number), m_State(MU_OUT),
      m_Self(uint16_t(m_Link.GetClientID())), m_Master(0), m_Ticket(0), m_Removed(false), m_Listing(false),
      m_LongSession(false), m_Cursor(0), m_ExtraOffset(0), m_SampleCount(0), m_RequestTime(0),
      m_Synchronized(false), m_Remainder(0)
{
    m_SessionTime.Periods = 0;
    m_SessionTime.Milliseconds = 0;
    m_Manager.SetConnection(m_Link.GetID(), this);
}

void MultiuserConnection::Release()
{
    m_Manager.SetConnection(m_Link.GetID(), NULL);
    delete this;
}

void MultiuserConnection::Process()
{
    if (m_State != MU_IN)
        return;
    if (m_Start.Current() - m_RequestTime > 300000.0f)
        RequestTime();
    float period = m_Manager.m_PredictionPeriod;
    if (!(period > 0))
        return;
    float elapsed = m_LastUpdate.Current() + m_Remainder;
    m_LastUpdate.Reset();
    int periods = elapsed / period > 65535 ? 65535 : (int)(elapsed / period);
    m_Remainder = periods == 65535 ? 0 : elapsed - periods * period;
    for (ObjectsTable::Iterator entry = m_Objects.Begin(); entry != m_Objects.End(); ++entry)
    {
        MUDistributedObject &object = *entry;
        if (object.owner == m_Self)
        {
            if (periods)
                UpdateObject(object, NULL, periods);
        }
        else
            PredictObject(object, periods);
    }
}

void MultiuserConnection::Receive(uint16_t code, const VNKByteArray &data)
{
    VNKMessageReader r(data);
    switch (code)
    {
    case 1001:
        // The module hello is independent of the client ID assigned by VSManager2.
        r.Word();
        break;
    case 1002:
        while (r.Remaining())
        {
            uint16_t id = r.Word();
            UserEvent(id, r.String(), MU_INCOMING);
        }
        break;
    case 1003:
    {
        uint8_t kind = r.Byte();
        uint16_t id = r.Word();
        if (kind == 1)
            UserEvent(id, r.String(), MU_INCOMING);
        else if (kind == 2)
            UserEvent(id, "", MU_OUTGOING);
        break;
    }
    case 1102:
        ReceiveSessions(r);
        break;
    case 1201:
    case 1202:
        EnterSession(r, code == 1201);
        break;
    case 1203:
    case 1204:
        m_Removed = code == 1204 && r.Remaining() && r.Byte() != 0;
        // The original session teardown also clears outstanding command answers.
        ResetSession();
        m_Answers.Clear();
        break;
    case 1205:
    case 1206:
        CompleteCommand(code == 1205 ? MU_LOCK : MU_UNLOCK);
        break;
    case 1207:
    {
        uint16_t id = r.Word();
        UserEvent(id, r.String(), MU_RENAMED);
        break;
    }
    case 1301:
    case 1302:
    case 1303:
    case 1304:
    case 1305:
    case 1306:
    case 1307:
    case 1308:
    case 1309:
    {
        static const int errors[] = {1, 2, 11, 10, 5, 12, 3, 4, 8};
        uint16_t cmd = r.Word();
        CompleteCommand(cmd, code == 1305 && cmd > 1104 ? 7 : errors[code - 1301]);
        break;
    }
    case 1310:
    {
        ObjectsTable::Iterator it = m_Pending.Find(r.Word());
        if (it != m_Pending.End())
        {
            m_Status[(*it).ObjectID] = -1;
            m_Pending.Remove(it);
        }
        break;
    }
    case 1403:
        while (r.Remaining())
        {
            XString name = r.String();
            r.Byte();
            uint16_t id = r.Word();
            m_Messages[id] = name;
            m_MessageIDs[name] = id;
        }
        break;
    case 1404:
        ReceiveMessage(r);
        break;
    case 1502:
        if (m_State == MU_IN || m_State == MU_ENTERING)
            ReceiveTime(r);
        break;
    case 1604:
    case 1605:
    case 1606:
    case 1607:
    case 1610:
        ReceiveObjectMessage(code, r);
        break;
    }
}

CKBOOL MultiuserConnection::IsMaster() const
{
    return m_Self == m_Master;
}

MUState MultiuserConnection::GetState() const
{
    return m_State;
}

CKBOOL MultiuserConnection::WasRemoved() const
{
    return m_Removed;
}

MultiuserTime MultiuserConnection::GetTime() const
{
    if (!m_Synchronized)
    {
        MultiuserTime zero = {0, 0};
        return zero;
    }
    MultiuserTime value = m_SessionTime;
    value.Milliseconds += m_Start.Current();
    while (value.Milliseconds > 14400000.0f)
    {
        ++value.Periods;
        value.Milliseconds -= 14400000.0f;
    }
    return value;
}

void MultiuserConnection::RequestTime()
{
    m_RequestTime = m_Start.Current();
    SendMessageBuffer(1501);
}

void MultiuserConnection::ReceiveTime(VNKMessageReader &r)
{
    MultiuserTime stamp = ReadTime(r, r.Remaining() == 8);
    float now = m_Start.Current();
    if (!m_Synchronized && !m_SampleCount)
    {
        m_Start.Reset();
        m_SampleCount = 1;
        RequestTime();
        return;
    }
    ClockSample sample;
    sample.RoundTrip = now - m_RequestTime;
    sample.Offset = stamp.Periods * 14400000.0 + stamp.Milliseconds - (m_RequestTime + now) * 0.5;
    int first = m_Synchronized ? 0 : 1;
    int i = m_SampleCount++;
    while (i > first && sample.RoundTrip < m_Samples[i - 1].RoundTrip)
    {
        m_Samples[i] = m_Samples[i - 1];
        --i;
    }
    m_Samples[i] = sample;
    if (m_SampleCount < 10)
    {
        RequestTime();
        return;
    }
    // Average the half of the samples with the shortest round trips.
    int count = (m_SampleCount - first) / 2;
    double offset = 0;
    for (int j = 0; j < count; ++j)
        offset += m_Samples[first + j].Offset;
    double time = offset / count + m_Start.Current();
    if (time < 0)
        time = 0;
    m_SessionTime.Periods = (int)(time / 14400000.0);
    m_SessionTime.Milliseconds = (float)(time - m_SessionTime.Periods * 14400000.0);
    m_Start.Reset();
    m_RequestTime = 0;
    m_SampleCount = 0;
    if (!m_Synchronized)
        SendMessageBuffer(1503);
    m_Synchronized = true;
}
