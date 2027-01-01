#include "CKAll.h"

#include "MultiuserConnection.h"

void MultiuserConnection::ResetSession()
{
    m_State = MU_OUT;
    m_Master = 0;
    for (int i = 0; i < 3; ++i)
        m_Users[i].Clear();
    m_MessageIDs.Clear();
    m_Messages.Clear();
    m_Objects.Clear();
    m_Pending.Clear();
    m_Classes.Clear();
    m_Watches.Clear();
    m_Listeners.Clear();
    m_Inbox.Clear();
    m_Status.Clear();
}

void MultiuserConnection::WriteClass(VNKMessageWriter &w, const MUClass &item)
{
    if (item.Properties.Size() > 32)
        throw VNKInvalidMessage();
    w.String(item.Name.CStr());
    w.Byte(item.Flags);
    w.Byte(uint8_t(item.Properties.Size()));
    for (int i = 0; i < item.Properties.Size(); ++i)
    {
        if (item.Properties[i].Binding == MU_ANIMATIONS)
        {
            w.Byte(255);
            continue;
        }
        int n = GetPropertySize(item.Properties[i]);
        if (n < 0)
            throw VNKInvalidMessage();
        if (item.Properties[i].Predict)
        {
            if (!n || n > 16)
                throw VNKInvalidMessage();
            ++n;
        }
        w.Byte(uint8_t(n));
    }
}

void MultiuserConnection::ReadClassTable(VNKMessageReader &r)
{
    m_Classes.Clear();
    while (r.Remaining())
    {
        XString name = r.String();
        uint16_t key = r.Word();
        for (int i = 0; i < m_Manager.Classes().Size(); ++i)
            if (name == m_Manager.Classes()[i].Name.CStr())
                m_Classes[key] = m_Manager.Classes()[i].ID;
    }
}

void MultiuserConnection::CompleteCommand(int cmd, int error)
{
    AnswersTable::Iterator it = m_Answers.Find(cmd);
    if (it == m_Answers.End())
        return;
    (*it).State = error ? MU_FAILURE : MU_SUCCESS;
    (*it).Error = error;
    if (error)
    {
        if (cmd == MU_JOIN || cmd == MU_CREATE)
            m_State = MU_OUT;
        else if (m_State == MU_LEAVING)
            m_State = MU_IN;
    }
}

void MultiuserConnection::EnterSession(VNKMessageReader &r, bool created)
{
    m_Removed = false;
    m_State = MU_IN;
    if (created)
    {
        MUAnswer &a = m_Answers[MU_CREATE];
        a.Session = r.Word();
        a.MaxPlayers = r.Word();
        m_Master = m_Self;
        m_Extra.Clear();
    }
    else
    {
        m_Master = r.Word();
        m_Answers[MU_JOIN].Master = m_Master;
        m_LongSession = r.Byte() != 0;
        m_Extra = r.Block();
        m_ExtraOffset = 0;
    }
    ReadClassTable(r);
    CompleteCommand(created ? MU_CREATE : MU_JOIN);
}

void MultiuserConnection::UserEvent(uint16_t id, const char *name, MUEvent event)
{
    XClassArray<MUUser> &q = m_Users[event];
    if (q.Size() >= 1024)
        q.PopFront();
    MUUser user;
    user.ID = id;
    user.Name = name;
    q.PushBack(user);
}

void MultiuserConnection::ReceiveSessions(VNKMessageReader &r)
{
    m_Sessions.Clear();
    m_Cursor = 0;
    while (r.Remaining())
    {
        MUSessionEntry s;
        s.ID = r.Word();
        s.Name = r.String();
        s.Master = r.String();
        s.Users = r.Word();
        s.MaxPlayers = r.Word();
        s.Flags = r.Byte();
        if (r.Byte())
            s.extra = r.Read(r.Dword());
        m_Sessions.PushBack(s);
    }
    m_Listing = false;
}

int MultiuserConnection::StartCommand(MUCommand cmd, CKBehavior *b)
{
    if (m_Answers.IsHere(cmd))
        return 9;
    try
    {
        VNKMessageWriter w;
        if (cmd == MU_CREATE)
        {
            CKParameter *type = GetSource(b, 1);
            if (type && type->GetDataSize() == 16)
                WriteWords(w, type->GetReadDataPtr(), 16);
            else
            {
                w.data.Resize(16);
                memset(w.data.Begin(), 0, 16);
            }
            w.String(ReadStringInput(b, 2).CStr());
            int players = ReadInput(b, 3, 2);
            w.Word(uint16_t(players < 2 ? 2 : players > 65535 ? 65535 : players));
            w.String(m_User.CStr());
            XString pass = ReadStringInput(b, 4);
            // A nonempty password follows a zero byte in the original create request.
            m_LongSession = !pass.Length() && ReadLocal(b, 0);
            w.Byte(m_LongSession ? 2 : 0);
            if (pass.Length())
                w.String(pass.CStr());
            VNKMessageWriter payload;
            for (int i = 5; i < b->GetInputParameterCount(); ++i)
                WriteParameter(payload, GetSource(b, i));
            w.Block(payload.data);
            for (int i = 0; i < m_Manager.Classes().Size(); ++i)
                WriteClass(w, m_Manager.Classes()[i]);
        }
        else if (cmd == MU_JOIN)
        {
            w.Word(uint16_t(ReadInput(b, 1)));
            w.String(m_User.CStr());
            XString pass = ReadStringInput(b, 2);
            if (pass.Length())
                w.String(pass.CStr());
        }
        if (!SendMessageBuffer(uint16_t(cmd), w))
            return 12;
        if (cmd == MU_CREATE || cmd == MU_JOIN)
        {
            m_State = MU_ENTERING;
            m_Start.Reset();
            m_LastUpdate.Reset();
            m_Remainder = 0;
            m_Synchronized = false;
            m_SampleCount = 0;
            m_SessionTime.Periods = 0;
            m_SessionTime.Milliseconds = 0;
            RequestTime();
        }
        if (cmd == MU_LEAVE || cmd == MU_LEAVE_CLIENT)
        {
            m_State = MU_LEAVING;
            if (!ReadLocal(b, 1, 1))
                return 0;
        }
        MUAnswer answer = {0};
        m_Answers.Insert(cmd, answer);
        return 0;
    }
    catch (const VNKInvalidMessage &)
    {
        return 12;
    }
}

const MUAnswer *MultiuserConnection::GetAnswer(MUCommand cmd)
{
    AnswersTable::Iterator it = m_Answers.Find(cmd);
    return it == m_Answers.End() ? NULL : &(*it);
}

void MultiuserConnection::EndCommand(MUCommand cmd, CKBehavior *)
{
    m_Answers.Remove(cmd);
}

CKBOOL MultiuserConnection::ListSessions(CKBehavior *b)
{
    VNKMessageWriter w;
    CKParameter *p = GetSource(b, 1);
    if (p && p->GetDataSize() == 16)
        WriteWords(w, p->GetReadDataPtr(), 16);
    else
    {
        w.data.Resize(16);
        memset(w.data.Begin(), 0, 16);
    }
    w.Byte(uint8_t((ReadInput(b, 2, 1) ? 1 : 0) | (ReadInput(b, 3, 1) ? 2 : 0) | (ReadInput(b, 4, 1) ? 4 : 0)));
    m_Listing = SendMessageBuffer(1101, w);
    return m_Listing;
}

int MultiuserConnection::GetSessionCount() const
{
    return m_Listing ? -1 : int(m_Sessions.Size());
}

const MUSession *MultiuserConnection::NextSession(CKBehavior *)
{
    if (m_Cursor >= m_Sessions.Size())
        return NULL;
    MUSessionEntry &s = m_Sessions[m_Cursor++];
    m_Extra = s.extra;
    m_ExtraOffset = 0;
    return &s;
}

void MultiuserConnection::ReadSessionParameter(CKParameterOut *out)
{
    try
    {
        VNKMessageReader r(m_Extra);
        r.pos = m_ExtraOffset;
        ReadParameter(r, out);
        m_ExtraOffset = r.pos;
    }
    catch (const VNKInvalidMessage &)
    {
        m_ExtraOffset = m_Extra.Size();
    }
}

void MultiuserConnection::SetUserName(const char *name)
{
    m_User = name;
    if (m_State == MU_IN)
    {
        VNKMessageWriter w;
        w.String(m_User.CStr());
        SendMessageBuffer(1110, w);
    }
}

void MultiuserConnection::RemoveUser(int id)
{
    if (IsMaster())
    {
        VNKMessageWriter w;
        w.Word(uint16_t(id));
        SendMessageBuffer(1109, w);
    }
}

CKBOOL MultiuserConnection::NextUser(MUEvent event, int &id, XString &name)
{
    if (event < MU_INCOMING || event > MU_RENAMED)
        return FALSE;
    XClassArray<MUUser> &q = m_Users[event];
    if (q.Size() == 0)
        return FALSE;
    id = q[0].ID;
    name = q[0].Name;
    q.PopFront();
    return TRUE;
}
