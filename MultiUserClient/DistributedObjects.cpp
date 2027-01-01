#include "CKAll.h"

#include "MultiuserConnection.h"

CKBeObject *MultiuserConnection::GetBoundObject(const MUDistributedObject &e) const
{
    return e.ObjectID ? (CKBeObject *)m_Context->GetObject(e.ObjectID) : NULL;
}

MUDistributedObject *MultiuserConnection::FindObject(CKBeObject *o)
{
    for (ObjectsTable::Iterator e = m_Objects.Begin(); e != m_Objects.End(); ++e)
        if ((*e).ObjectID == o->GetID())
            return &(*e);
    return NULL;
}

const MUClass *MultiuserConnection::GetObjectClass(uint16_t type) const
{
    ClassesTable::ConstIterator it = m_Classes.Find(type);
    return it == m_Classes.End() ? NULL : m_Manager.GetClass((*it));
}

bool MultiuserConnection::Is3dEntity(CKBeObject *obj)
{
    return obj && CKIsChildClassOf(obj->GetClassID(), CKCID_3DENTITY);
}

int MultiuserConnection::GetPropertySize(const MUProperty &field) const
{
    switch (field.Binding)
    {
    case MU_VISIBILITY:
        return 1;
    case MU_BLEND:
        return 3;
    case MU_ATTENUATION:
        return 12;
    default:
        return GetValueSize(m_Context, field.Type);
    }
}

VNKByteArray MultiuserConnection::GetPropertyValue(const MUProperty &field, CKBeObject *object, CKParameter *p)
{
    VNKMessageWriter w;

    if (field.Binding == MU_VISIBILITY)
        w.Byte(object->IsVisible() != FALSE);
    else if (field.Binding == MU_RECTANGLE && CKIsChildClassOf(object->GetClassID(), CKCID_2DENTITY))
    {
        VxRect rect;
        ((CK2dEntity *)object)->GetRect(rect);
        WriteWords(w, &rect, 16);
    }
    else if (field.Binding >= MU_AMBIENT && CKIsChildClassOf(object->GetClassID(), CKCID_MATERIAL))
    {
        CKMaterial *material = (CKMaterial *)object;
        switch (field.Binding)
        {
        case MU_AMBIENT:
            WriteWords(w, &material->GetAmbient(), 16);
            break;
        case MU_DIFFUSE:
            WriteWords(w, &material->GetDiffuse(), 16);
            break;
        case MU_EMISSIVE:
            WriteWords(w, &material->GetEmissive(), 16);
            break;
        case MU_SPECULAR:
            WriteWords(w, &material->GetSpecular(), 16);
            break;
        case MU_POWER:
            w.Float(material->GetPower());
            break;
        case MU_BLEND:
            w.Byte(material->AlphaBlendEnabled() != FALSE);
            w.Byte(material->GetSourceBlend());
            w.Byte(material->GetDestBlend());
            break;
        default:
            break;
        }
    }
    else if (field.Binding >= MU_ATTENUATION && field.Binding <= MU_RANGE &&
             CKIsChildClassOf(object->GetClassID(), CKCID_LIGHT))
    {
        CKLight *light = (CKLight *)object;
        if (field.Binding == MU_COLOR)
            WriteWords(w, &light->GetColor(), 16);
        else if (field.Binding == MU_RANGE)
            w.Float(light->GetRange());
        else
        {
            w.Float(light->GetConstantAttenuation());
            w.Float(light->GetLinearAttenuation());
            w.Float(light->GetQuadraticAttenuation());
        }
    }
    else if (field.Binding != MU_VALUE && field.Binding <= MU_WORLD_SCALE && Is3dEntity(object))
    {
        CK3dEntity *e = (CK3dEntity *)object;
        if (field.Binding == MU_ROTATION || field.Binding == MU_LOCAL_ROTATION)
        {
            VxQuaternion q;
            e->GetQuaternion(&q, field.Binding == MU_LOCAL_ROTATION ? e->GetParent() : NULL);
            WriteWords(w, &q, 16);
        }
        else
        {
            VxVector v;
            if (field.Binding == MU_POSITION || field.Binding == MU_LOCAL_POSITION)
                e->GetPosition(&v, field.Binding == MU_LOCAL_POSITION ? e->GetParent() : NULL);
            else
                e->GetScale(&v, field.Binding == MU_SCALE);
            WriteWords(w, &v, 12);
        }
    }
    else if (p)
        WriteParameter(w, p);
    int size = GetPropertySize(field);
    if (size < 0)
        throw VNKInvalidMessage();
    if (!w.data.Size())
    {
        w.data.Resize(size ? size : 1);
        memset(w.data.Begin(), 0, w.data.Size());
    }
    if (size && int(w.data.Size()) != size)
        throw VNKInvalidMessage();
    return w.data;
}

void MultiuserConnection::ApplyTransform(MUDistributedObject &e, uint32_t mask)
{
    const MUClass *item = GetObjectClass(e.type);
    CKBeObject *object = GetBoundObject(e);
    if (!item || !object || e.fields.Size() != item->Properties.Size())
        return;

    for (int i = 0; i < e.fields.Size(); ++i)
    {
        if (!(mask & (1u << i)))
            continue;
        MUPropertyBinding kind = item->Properties[int(i)].Binding;
        VNKMessageReader r(e.fields[i]);
        if (kind == MU_VALUE)
            continue;
        if (kind == MU_VISIBILITY)
        {
            object->Show(r.Byte() ? CKSHOW : CKHIDE);
            continue;
        }
        if (kind == MU_RECTANGLE && CKIsChildClassOf(object->GetClassID(), CKCID_2DENTITY))
        {
            VxRect rect;
            memcpy(&rect, ReadWords(r, 16).Begin(), 16);
            ((CK2dEntity *)object)->SetRect(rect);
            continue;
        }
        if (kind >= MU_AMBIENT && CKIsChildClassOf(object->GetClassID(), CKCID_MATERIAL))
        {
            CKMaterial *material = (CKMaterial *)object;
            if (kind == MU_POWER)
                material->SetPower(r.Float());
            else if (kind == MU_BLEND)
            {
                material->EnableAlphaBlend(r.Byte());
                material->SetSourceBlend((VXBLEND_MODE)r.Byte());
                material->SetDestBlend((VXBLEND_MODE)r.Byte());
            }
            else
            {
                VxColor color;
                memcpy(&color, ReadWords(r, 16).Begin(), 16);
                if (kind == MU_AMBIENT)
                    material->SetAmbient(color);
                if (kind == MU_DIFFUSE)
                    material->SetDiffuse(color);
                if (kind == MU_SPECULAR)
                    material->SetSpecular(color);
                if (kind == MU_EMISSIVE)
                    material->SetEmissive(color);
            }
            continue;
        }
        if (!Is3dEntity(object))
            continue;
        CK3dEntity *target = (CK3dEntity *)object;
        if (kind == MU_ANIMATIONS && CKIsChildClassOf(object->GetClassID(), CKCID_CHARACTER))
        {
            e.animation.Receive((CKCharacter *)target, e.stamp, e.fields[i]);
            continue;
        }
        if (kind >= MU_ATTENUATION && kind <= MU_RANGE && CKIsChildClassOf(object->GetClassID(), CKCID_LIGHT))
        {
            CKLight *light = (CKLight *)target;
            if (kind == MU_COLOR)
            {
                VxColor color;
                memcpy(&color, ReadWords(r, 16).Begin(), 16);
                light->SetColor(color);
            }
            else if (kind == MU_RANGE)
                light->SetRange(r.Float());
            else
            {
                light->SetConstantAttenuation(r.Float());
                light->SetLinearAttenuation(r.Float());
                light->SetQuadraticAttenuation(r.Float());
            }
            continue;
        }
        if (kind == MU_ROTATION || kind == MU_LOCAL_ROTATION)
        {
            VxQuaternion q;
            q.x = r.Float();
            q.y = r.Float();
            q.z = r.Float();
            q.w = r.Float();
            target->SetQuaternion(&q, kind == MU_LOCAL_ROTATION ? target->GetParent() : NULL, FALSE, TRUE);
        }
        if (kind == MU_POSITION || kind == MU_SCALE || kind == MU_LOCAL_POSITION || kind == MU_WORLD_SCALE)
        {
            VxVector v;
            v.x = r.Float();
            v.y = r.Float();
            v.z = r.Float();
            if (kind == MU_POSITION || kind == MU_LOCAL_POSITION)
                target->SetPosition(&v, kind == MU_LOCAL_POSITION ? target->GetParent() : NULL);
            else
                target->SetScale(&v, FALSE, kind == MU_SCALE);
        }
    }
}

void MultiuserConnection::SetPropertyOutputs(CKBehavior *b, const MUDistributedObject &e, int offset)
{
    const MUClass *item = GetObjectClass(e.type);
    if (!item || item->Properties.Size() != e.fields.Size())
        return;
    for (int i = 0; i < e.fields.Size() && offset < b->GetOutputParameterCount(); ++i)
    {
        if (item->Properties[i].Binding != MU_VALUE)
            continue;
        VNKMessageReader r(e.fields[i]);
        ReadParameter(r, b->GetOutputParameter(offset++));
    }
}

void MultiuserConnection::ActivateEvent(CKBehavior *b, MUEvent ev, const MUDistributedObject &e)
{
    if (ev == MU_CREATED)
    {
        b->SetOutputParameterValue(0, &e.stamp);
        SetStringOutput(b, 1, e.name);
        SetIntegerOutput(b, 2, e.id);
        SetIntegerOutput(b, 3, e.owner);
        SetPropertyOutputs(b, e, 4);
    }
    if (ev == MU_DESTROYED)
    {
        b->SetOutputParameterValue(0, &e.ObjectID);
        SetIntegerOutput(b, 1, e.id);
    }
    if (ev == MU_OWNER)
        SetIntegerOutput(b, 0, e.owner);
    if (ev == MU_PROPERTY)
    {
        b->SetOutputParameterValue(0, &e.stamp);
        const char *field = (const char *)b->GetLocalParameterReadDataPtr(1);
        const MUClass *item = GetObjectClass(e.type);
        if (!field || !item || e.fields.Size() != item->Properties.Size())
            return;
        for (int i = 0; i < e.fields.Size(); ++i)
            if (!strcmp(field, item->Properties[int(i)].Name.CStr()))
            {
                VNKMessageReader r(e.fields[i]);
                ReadParameter(r, b->GetOutputParameter(1));
                break;
            }
    }
    ActivateListener(b, ev == MU_OWNER && !e.owner ? 3 : 2);
}

void MultiuserConnection::Notify(MUEvent event, const MUDistributedObject &e, uint32_t mask)
{
    for (WatchesTable::Iterator watch = m_Watches.Begin(); watch != m_Watches.End(); ++watch)
    {
        CKBehavior *b = (CKBehavior *)m_Context->GetObject(watch.GetKey());
        if (!b)
            continue;
        MUEvent ev = (*watch).event;
        if (ev != event && !(ev == MU_PROPERTIES && event == MU_PROPERTY))
            continue;
        if (ev == MU_CREATED)
        {
            if (!GetObjectClass(e.type) || ReadLocal(b, 0, -1) != GetObjectClass(e.type)->ID)
                continue;
        }
        else if (ev != MU_DESTROYED && (!e.ObjectID || b->GetInputParameterObject(1) != GetBoundObject(e)))
            continue;
        if (ev == MU_PROPERTIES)
        {
            SetPropertyOutputs(b, e, 0);
            continue;
        }
        if (ev == MU_PROPERTY)
        {
            const MUClass *item = GetObjectClass(e.type);
            const char *name = (const char *)b->GetLocalParameterReadDataPtr(1);
            bool match = false;
            if (name && item && e.fields.Size() == item->Properties.Size())
                for (int i = 0; i < item->Properties.Size(); ++i)
                    if (mask & (1u << i))
                        match |= !strcmp(name, item->Properties[i].Name.CStr());
            if (!match)
                continue;
        }
        if (ev == MU_OWNER)
        {
            ActivateEvent(b, ev, e);
            continue;
        }
        XClassArray<MUDistributedObject> &queue = (*watch).queue;
        if (queue.Size() < 64)
            queue.PushBack(e);
        if (queue.Size() == 1)
            ActivateEvent(b, ev, e);
    }
}

uint32_t MultiuserConnection::ReadFields(MUDistributedObject &e, VNKMessageReader &r, uint32_t mask)
{
    const MUClass *item = GetObjectClass(e.type);
    if (!item)
        throw VNKInvalidMessage();
    if (!e.fields.Size())
        e.fields.Resize(item->Properties.Size());
    if (!e.predictions.Size())
        e.predictions.Resize(item->Properties.Size());
    if (e.fields.Size() != item->Properties.Size() || e.predictions.Size() != e.fields.Size())
        throw VNKInvalidMessage();
    if (e.fields.Size() < 32)
        mask &= (1u << e.fields.Size()) - 1;
    for (int i = 0; i < item->Properties.Size(); ++i)
        if (mask & (1u << i))
        {
            if (item->Properties[i].Binding == MU_ANIMATIONS)
            {
                VNKMessageWriter w;
                w.Block(r.Block());
                e.fields[i] = w.data;
                continue;
            }
            int size = GetPropertySize(item->Properties[i]);
            if (size < 0)
                throw VNKInvalidMessage();
            const MUProperty &field = item->Properties[i];
            if (field.Predict)
            {
                int state = r.Byte();
                VNKByteArray value = r.Read(size);
                MUPrediction &prediction = e.predictions[i];
                MultiuserTime now = GetTime();
                if (!prediction.Receive(field, state, value, e.stamp, now) ||
                    !prediction.Evaluate(field, now, 0, e.fields[i]))
                    mask &= ~(1u << i);
            }
            else if (size)
                e.fields[i] = r.Read(size);
            else
            {
                VNKMessageWriter w;
                w.String(r.String());
                e.fields[i] = w.data;
            }
        }
    return mask;
}

void MultiuserConnection::PredictObject(MUDistributedObject &e, int periods)
{
    const MUClass *item = GetObjectClass(e.type);
    if (!item || !e.owner || e.predictions.Size() != item->Properties.Size() ||
        e.fields.Size() != e.predictions.Size())
        return;
    uint32_t mask = 0;
    MultiuserTime now = GetTime();
    for (int i = 0; i < e.fields.Size(); ++i)
    {
        const MUProperty &field = item->Properties[i];
        if (field.Binding == MU_ANIMATIONS)
        {
            CKBeObject *object = GetBoundObject(e);
            if (object && CKIsChildClassOf(object->GetClassID(), CKCID_CHARACTER))
                e.animation.Evaluate((CKCharacter *)object, field.Settings, now, periods);
            continue;
        }
        if (field.Predict && e.predictions[i].Evaluate(field, now, periods, e.fields[i]))
            mask |= 1u << i;
    }
    if (mask)
    {
        ApplyTransform(e, mask);
        Notify(MU_PROPERTY, e, mask);
    }
}

void MultiuserConnection::ReceiveObjectMessage(uint16_t code, VNKMessageReader &r)
{
    if (code == 1604)
    {
        uint16_t type = r.Word(), request = r.Word(), id = r.Word();
        ObjectsTable::Iterator it = m_Pending.Find(request);
        if (it == m_Pending.End() || (*it).type != type)
            return;
        MUDistributedObject &e = (*it);
        e.id = id;
        m_Status[e.ObjectID] = 1;
        m_Objects[id] = e;
        m_Pending.Remove(it);
    }
    else if (code == 1605)
    {
        MUDistributedObject e;
        e.type = r.Word();
        e.owner = r.Word();
        e.id = r.Word();
        e.name = r.String();
        e.stamp = ReadTime(r, m_LongSession);
        if (!GetObjectClass(e.type))
            return;
        ReadFields(e, r, ~0u);
        m_Objects[e.id] = e;
        Notify(MU_CREATED, e);
    }
    else if (code == 1607)
    {
        MultiuserTime time = ReadTime(r, m_LongSession);
        while (r.Remaining())
        {
            uint16_t id = r.Word();
            if (!m_Objects.IsHere(id))
                return;
            MUDistributedObject &e = m_Objects[id];
            uint32_t mask = r.Dword();
            e.stamp = time;
            mask = ReadFields(e, r, mask);
            if (!mask)
                continue;
            ApplyTransform(e, mask);
            Notify(MU_PROPERTY, e, mask);
        }
    }
    else
    {
        uint16_t id = r.Word();
        ObjectsTable::Iterator it = m_Objects.Find(id);
        if (it == m_Objects.End())
            return;
        MUDistributedObject &e = (*it);
        if (code == 1606)
        {
            if (e.owner != m_Self)
                Notify(MU_DESTROYED, e);
            m_Status.Remove(e.ObjectID);
            m_Objects.Remove(it);
        }
        else if (code == 1610)
        {
            uint16_t owner = r.Word();
            if (owner != e.owner)
            {
                e.animation = MUAnimationPrediction();
                e.predictions.Clear();
                e.predictions.Resize(e.fields.Size());
                e.owner = owner;
            }
            if (e.ObjectID)
                m_Status[e.ObjectID] = e.owner == m_Self ? 1 : -1;
            Notify(MU_OWNER, e);
        }
    }
}

void MultiuserConnection::UpdateObject(MUDistributedObject &e, CKBehavior *b, int periods)
{
    const MUClass *item = GetObjectClass(e.type);
    CKBeObject *obj = GetBoundObject(e);
    if (!item || !obj || e.owner != m_Self || e.fields.Size() != item->Properties.Size() ||
        e.predictions.Size() != e.fields.Size())
        return;
    uint32_t masks[2] = {0, 0};
    VNKMessageWriter changes[2];
    int input = 2;
    MultiuserTime time = GetTime();
    for (int i = 0; i < item->Properties.Size(); ++i)
    {
        const MUProperty &f = item->Properties[i];
        bool user = f.Binding == MU_VALUE;
        if (b && !user)
            continue;
        if (!b && user && !f.Predict)
            continue;
        if (f.Binding == MU_ANIMATIONS)
        {
            if (CKIsChildClassOf(obj->GetClassID(), CKCID_CHARACTER) &&
                e.animation.Sample((CKCharacter *)obj, f.Settings, periods, e.fields[i]))
            {
                masks[1] |= 1u << i;
                changes[1].Append(e.fields[i]);
            }
            continue;
        }
        VNKByteArray value =
            user && !b ? e.fields[i] : GetPropertyValue(f, obj, user ? GetSource(b, input++) : NULL);
        int channel = f.Unreliable || f.Predict ? 1 : 0;
        if (f.Predict)
        {
            int state = e.predictions[i].Sample(f, value, time, periods);
            e.fields[i] = value;
            if (!state)
                continue;
            changes[channel].Byte(state);
        }
        else
        {
            if (VNKEqualBuffers(value, e.fields[i]))
                continue;
            e.fields[i] = value;
        }
        masks[channel] |= 1u << i;
        changes[channel].Append(value);
    }
    for (int i = 0; i < 2; ++i)
    {
        if (!masks[i])
            continue;
        VNKMessageWriter w;
        e.stamp = time;
        WriteTime(w);
        w.Word(e.id);
        w.Dword(masks[i]);
        w.Append(changes[i].data);
        SendMessageBuffer(1607, w, i == 0);
        Notify(MU_PROPERTY, e, masks[i]);
    }
}

CKBOOL MultiuserConnection::Watch(CKBehavior *b, MUEvent ev, CKBOOL on)
{
    if (!on)
    {
        m_Watches.Remove(b->GetID());
        return TRUE;
    }
    if (ev != MU_CREATED && ev != MU_DESTROYED)
    {
        CKBeObject *obj = (CKBeObject *)b->GetInputParameterObject(1);
        MUDistributedObject *e = obj ? FindObject(obj) : NULL;
        if (!e)
            return FALSE;
        if (ev == MU_PROPERTIES)
            SetPropertyOutputs(b, *e, 0);
    }
    MUListener listener;
    listener.event = ev;
    m_Watches.Insert(b->GetID(), listener);
    return TRUE;
}

void MultiuserConnection::NextEvent(CKBehavior *b, MUEvent ev)
{
    WatchesTable::Iterator it = m_Watches.Find(b->GetID());
    if (it == m_Watches.End())
        return;
    XClassArray<MUDistributedObject> &q = (*it).queue;
    if (q.Size() != 0)
        q.PopFront();
    if (q.Size() != 0)
        ActivateEvent(b, ev, q[0]);
}

CKBOOL MultiuserConnection::ObjectCommand(CKBehavior *b, MUObjectAction action, CKBeObject *obj)
{
    try
    {
        VNKMessageWriter w;
        MUDistributedObject *e = FindObject(obj);
        if (action == MU_NEW)
        {
            if (e)
                return FALSE;
            int type = ReadLocal(b, 0, -1);
            const MUClass *item = m_Manager.GetClass(type);
            if (!item || item->Properties.Size() > 32)
                return FALSE;
            MUDistributedObject ent;
            for (ClassesTable::Iterator pair = m_Classes.Begin(); pair != m_Classes.End(); ++pair)
                if ((*pair) == type)
                    ent.type = pair.GetKey();
            if (!ent.type || m_Pending.Size() >= 1024)
                return FALSE;
            for (ObjectsTable::Iterator it = m_Pending.Begin(); it != m_Pending.End();)
                if ((*it).ObjectID == obj->GetID())
                    it = m_Pending.Remove(it);
                else
                    ++it;
            while (!++m_Ticket || m_Pending.IsHere(m_Ticket))
            {
            }
            ent.name = ReadStringInput(b, 2);
            ent.ObjectID = obj->GetID();
            ent.owner = m_Self;
            ent.stamp = GetTime();
            w.Word(ent.type);
            w.Word(m_Ticket);
            w.String(ent.name.CStr());
            WriteTime(w);
            ent.predictions.Resize(item->Properties.Size());
            int input = 3;
            for (int i = 0; i < item->Properties.Size(); ++i)
            {
                if (item->Properties[i].Binding == MU_ANIMATIONS)
                {
                    if (!CKIsChildClassOf(obj->GetClassID(), CKCID_CHARACTER))
                        return FALSE;
                    VNKByteArray animation;
                    ent.animation.Sample((CKCharacter *)obj, item->Properties[i].Settings, 0, animation);
                    w.Append(animation);
                    ent.fields.PushBack(animation);
                    continue;
                }
                VNKByteArray v =
                    GetPropertyValue(item->Properties[i], obj,
                                     item->Properties[i].Binding == MU_VALUE ? GetSource(b, input++) : NULL);
                const MUProperty &field = item->Properties[i];
                if (field.Predict)
                    w.Byte(ent.predictions[i].Sample(field, v, ent.stamp, 0));
                w.Append(v);
                ent.fields.PushBack(v);
            }
            if (!SendMessageBuffer(1603, w))
                return FALSE;
            m_Pending.Insert(m_Ticket, ent);
            m_Status[obj->GetID()] = 0;
            return TRUE;
        }
        if (action == MU_BIND)
        {
            ObjectsTable::Iterator it = m_Objects.Find(uint16_t(ReadInput(b, 1)));
            if (it == m_Objects.End() || e || GetBoundObject((*it)))
                return FALSE;
            (*it).ObjectID = obj->GetID();
            ApplyTransform((*it), ~0u);
            return TRUE;
        }
        if (!e)
            return FALSE;
        w.Word(e->id);
        if (action == MU_TAKE)
        {
            m_Status[e->ObjectID] = 0;
            return SendMessageBuffer(1609, w);
        }
        if (e->owner != m_Self)
            return FALSE;
        return SendMessageBuffer(action == MU_RELEASE ? 1608 : 1606, w);
    }
    catch (const VNKInvalidMessage &)
    {
        return FALSE;
    }
}

int MultiuserConnection::ObjectStatus(CKBeObject *obj, int &id)
{
    MUDistributedObject *e = FindObject(obj);
    id = e ? e->id : 0;
    return m_Status.IsHere(obj->GetID()) ? m_Status[obj->GetID()] : -1;
}

int MultiuserConnection::GetOwner(CKBeObject *obj, CKBOOL &localOwner)
{
    MUDistributedObject *e = FindObject(obj);
    localOwner = e && e->owner == m_Self;
    return e ? e->owner : 0;
}

void MultiuserConnection::SetProperties(CKBehavior *b, CKBeObject *obj)
{
    MUDistributedObject *e = FindObject(obj);
    if (!e)
        return;
    try
    {
        UpdateObject(*e, b);
    }
    catch (const VNKInvalidMessage &)
    {
    }
}
