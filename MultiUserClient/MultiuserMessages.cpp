#include "CKAll.h"

#include "MultiuserConnection.h"

void MultiuserConnection::ReceiveMessage(VNKMessageReader &r)
{
    int from = r.Word();
    CKBOOL priv = r.Byte();
    uint16_t id = r.Word();
    if (!m_Messages.IsHere(id))
        return;
    for (ListenersTable::Iterator entry = m_Listeners.Begin(); entry != m_Listeners.End(); ++entry)
        if ((*entry) == m_Messages[id])
        {
            CKBehavior *beh = (CKBehavior *)m_Context->GetObject(entry.GetKey());
            if (!beh)
                continue;
            XClassArray<MUMessage> &q = m_Inbox[entry.GetKey()];
            if (q.Size() >= 128)
                continue;
            MUMessage message;
            message.sender = from;
            message.priv = priv;
            VNKMessageReader payload = r;
            message.payload = payload.Read(payload.Remaining());
            q.PushBack(message);
            if (q.Size() == 1)
            {
                int index = 0;
                beh->SetLocalParameterValue(0, &index);
                ReadPayload(beh, 0, beh->GetInputParameterCount() > 2);
                beh->Activate();
            }
        }
}

bool MultiuserConnection::ReadPayload(CKBehavior *b, int i, bool array)
{
    XClassArray<MUMessage> &q = m_Inbox[b->GetID()];
    if (i < 0 || i >= q.Size())
        return false;
    MUMessage &msg = q[i];
    VNKMessageReader r(msg.payload);
    SetIntegerOutput(b, 0, msg.sender);
    SetIntegerOutput(b, 1, msg.priv);
    if (array)
        ReadArray(r, b);
    else
        for (int j = 2; j < b->GetOutputParameterCount(); ++j)
            ReadParameter(r, b->GetOutputParameter(j));
    if (i == 0)
    {
        int one = 1;
        b->SetLocalParameterValue(0, &one);
        b->ActivateOutput(1);
    }
    return true;
}

void MultiuserConnection::Send(CKBehavior *b, CKBOOL array, CKBOOL list)
{
    try
    {
        const char *message = m_Context->GetMessageManager()->GetMessageTypeName(ReadInput(b, 1, -1));
        if (!message)
            return;
        VNKMessageWriter w, payload;
        if (array)
            WriteArray(payload, b);
        else
            for (int i = 3; i < b->GetInputParameterCount(); ++i)
                WriteParameter(payload, GetSource(b, i));
        MessageIDsTable::Iterator it = m_MessageIDs.Find(message);
        bool named = it == m_MessageIDs.End();
        if (named)
        {
            w.String(message);
            w.Byte(uint8_t((ReadLocal(b, 1) ? 1 : 0) | (ReadLocal(b, list ? 3 : 2) ? 2 : 0)));
        }
        else
            w.Word((*it));
        if (list)
        {
            CKDataArray *a = (CKDataArray *)b->GetInputParameterObject(2);
            XArray<uint16_t> ids;
            for (int i = 0; i < a->GetRowCount(); ++i)
            {
                int id = 0;
                a->GetElementValue(i, 0, &id);
                if (!ReadLocal(b, 2) || id != m_Self)
                    ids.PushBack(uint16_t(id));
            }
            if (ids.Size() == 0 || ids.Size() > 65535)
                return;
            w.Word(uint16_t(ids.Size()));
            for (int i = 0; i < ids.Size(); ++i)
                w.Word(ids[i]);
        }
        else
            w.Word(uint16_t(ReadInput(b, 2)));
        w.Block(payload.data);
        SendMessageBuffer(uint16_t((named ? 1401 : 1402) + (list ? 4 : 0)), w, named || ReadLocal(b, 0, 1));
    }
    catch (const VNKInvalidMessage &)
    {
    }
}

void MultiuserConnection::Listen(CKBehavior *b, int message, CKBOOL on)
{
    m_Inbox.Remove(b->GetID());
    m_Listeners.Remove(b->GetID());
    if (on)
    {
        const char *name = m_Context->GetMessageManager()->GetMessageTypeName(message);
        if (name)
            m_Listeners[b->GetID()] = name;
    }
}

CKBOOL MultiuserConnection::ReadMessage(CKBehavior *b, int, int index, CKBOOL array)
{
    try
    {
        return ReadPayload(b, index, array);
    }
    catch (const VNKInvalidMessage &)
    {
        return FALSE;
    }
}
