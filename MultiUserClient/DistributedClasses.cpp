#include "CKMultiuserManager.h"

#include <string.h>

const MUProperty *MUClass::FindProperty(const char *name) const
{
    if (name)
        for (int i = 0; i < Properties.Size(); ++i)
            if (!strcmp(Properties[i].Name.CStr(), name))
                return &Properties[i];
    return NULL;
}

const MUClass *CKMultiuserManager::GetClass(int id) const
{
    for (int i = 0; i < m_Classes.Size(); ++i)
        if (m_Classes[i].ID == id)
            return &m_Classes[i];
    return NULL;
}

CKERROR CKMultiuserManager::SetClasses(const XClassArray<MUClass> &classes)
{
    XString entries = "None=-1";
    for (int i = 0; i < classes.Size(); ++i)
    {
        const MUClass &item = classes[i];
        if (item.ID < 0 || item.ID >= 65536 || !item.Name.Length() || strpbrk(item.Name.CStr(), ",="))
            return CKERR_INVALIDPARAMETER;
        for (int j = 0; j < i; ++j)
            if (classes[j].ID == item.ID || !strcmp(classes[j].Name.CStr(), item.Name.CStr()))
                return CKERR_INVALIDPARAMETER;
        if (item.Properties.Size() > 32)
            return CKERR_INVALIDPARAMETER;
        for (int j = 0; j < item.Properties.Size(); ++j)
        {
            const MUProperty &field = item.Properties[j];
            if ((field.Binding == MU_POSITION || field.Binding == MU_SCALE || field.Binding == MU_LOCAL_POSITION ||
                 field.Binding == MU_WORLD_SCALE) &&
                field.Type != CKPGUID_VECTOR)
                return CKERR_INVALIDPARAMETER;
            if ((field.Binding == MU_ROTATION || field.Binding == MU_LOCAL_ROTATION) &&
                field.Type != CKPGUID_QUATERNION)
                return CKERR_INVALIDPARAMETER;
        }
        entries << "," << item.Name << "=" << item.ID;
    }
    CKERROR err = m_Context->GetParameterManager()->ChangeEnumDeclaration(CKPGUID_MUCLASS, entries.Str());
    if (err == CK_OK)
        m_Classes = classes;
    return err;
}

static void SetInput(CKBehavior *beh, int index, const char *name, CKGUID type)
{
    CKParameterIn *in = beh->GetInputParameter(index);
    if (!in)
        beh->CreateInputParameter((CKSTRING)name, type);
    else
    {
        in->SetName((CKSTRING)name);
        if (in->GetGUID() != type)
            in->SetGUID(type);
    }
}

static void SetOutput(CKBehavior *beh, int index, const MUProperty &property)
{
    CKParameterOut *out = beh->GetOutputParameter(index);
    if (!out)
        beh->CreateOutputParameter((CKSTRING)property.Name.CStr(), property.Type);
    else
    {
        out->SetName((CKSTRING)property.Name.CStr());
        if (out->GetGUID() != property.Type)
            out->SetGUID(property.Type);
    }
}

static int PredictionInputs(CKBehavior *beh, CKParameterManager *pm, const MUProperty *property)
{
    if (!property || !property->Predict)
        return 0;
    CKGUID type = property->Type;
    if (type == CKGUID(0x478F3846, 0x2A084017))
    {
        SetInput(beh, 0, "(L) Max Send Period Factor", CKPGUID_INT);
        SetInput(beh, 1, "(R) Max Wait Period Factor", CKPGUID_INT);
        return 2;
    }
    if (type != CKPGUID_VECTOR && type != CKPGUID_QUATERNION && type != CKPGUID_COLOR && type != CKPGUID_RECT &&
        type != CKPGUID_2DVECTOR && type != CKPGUID_EULERANGLES && type != CKGUID(0x6B455D87, 0x7DC114C6) &&
        !pm->IsDerivedFrom(type, CKPGUID_FLOAT))
        return 0;

    SetInput(beh, 0, "(L) Min Send Period Factor", CKPGUID_INT);
    SetInput(beh, 1, "(L) Max Send Period Factor", CKPGUID_INT);
    SetInput(beh, 2, "(L) Threshold", type == CKPGUID_QUATERNION ? CKPGUID_ANGLE : CKPGUID_FLOAT);
    SetInput(beh, 3, "(L) Tolerance Min", CKPGUID_PERCENTAGE);
    SetInput(beh, 4, "(L) Tolerance Max", CKPGUID_PERCENTAGE);
    int count = 5;
    if (type == CKPGUID_VECTOR)
    {
        SetInput(beh, count++, "(L/R) Medium Angle", CKPGUID_ANGLE);
        SetInput(beh, count++, "(R) Large Angle", CKPGUID_ANGLE);
    }
    SetInput(beh, count++, "(R) Follow Speed", CKPGUID_PERCENTAGE);
    SetInput(beh, count++, "(R) Max Wait Period Factor", CKPGUID_INT);
    return count;
}

CKERROR MUClassSettings(const CKBehaviorContext &ctx, MUClassBehavior action)
{
    CKBehavior *beh = ctx.Behavior;
    CKMultiuserManager *manager = CKMultiuserManager::GetManager(ctx.Context);
    if (!manager || !beh)
        return CKBR_GENERICERROR;
    if (ctx.CallbackMessage != CKM_BEHAVIORATTACH && ctx.CallbackMessage != CKM_BEHAVIORSETTINGSEDITED)
        return CK_OK;

    int type = -1;
    beh->GetLocalParameterValue(0, &type);
    const MUClass *item = manager->GetClass(type);
    int inputs = -1, outputs = -1;
    if (action == MU_PREDICTION)
    {
        const char *name = (const char *)beh->GetLocalParameterReadDataPtr(1);
        inputs = PredictionInputs(beh, ctx.Context->GetParameterManager(), item ? item->FindProperty(name) : NULL);
    }
    else
    {
        if (item || action != MU_CREATED_OUTPUTS)
            beh->SetLocalParameterValue(action == MU_PROPERTY_OUTPUT ? 2 : 1, &type);
        if (!item)
        {
            int none = -1;
            beh->SetLocalParameterValue(0, &none);
        }
        if (action != MU_CREATED_OUTPUTS)
        {
            CKParameterIn *object = beh->GetInputParameter(1);
            CKGUID guid = item ? item->ObjectType : CKPGUID_BEOBJECT;
            if (object && object->GetGUID() != guid)
                object->SetGUID(guid);
        }
        if (action == MU_PROPERTY_OUTPUT)
        {
            const char *name = (const char *)beh->GetLocalParameterReadDataPtr(1);
            const MUProperty *field = item ? item->FindProperty(name) : NULL;
            if (item && (!field || field->Binding != MU_VALUE))
            {
                field = NULL;
                for (int i = 0; i < item->Properties.Size(); ++i)
                    if (item->Properties[i].Binding == MU_VALUE)
                    {
                        field = &item->Properties[i];
                        break;
                    }
            }
            beh->EnableOutputParameter(1, field != NULL);
            if (field)
            {
                beh->SetLocalParameterValue(1, (void *)field->Name.CStr(), field->Name.Length() + 1);
                SetOutput(beh, 1, *field);
            }
            else if (!item)
            {
                char empty[] = "";
                beh->SetLocalParameterValue(1, empty, 1);
            }
            return CK_OK;
        }
        if (action == MU_CREATE_INPUTS || action == MU_SET_INPUTS)
            inputs = action == MU_CREATE_INPUTS ? 3 : 2;
        else
            outputs = action == MU_CREATED_OUTPUTS ? 4 : 0;
        if (item)
            for (int i = 0; i < item->Properties.Size(); ++i)
            {
                const MUProperty &field = item->Properties[i];
                if (field.Binding != MU_VALUE)
                    continue;
                if (inputs >= 0)
                    SetInput(beh, inputs++, field.Name.CStr(), field.Type);
                else
                    SetOutput(beh, outputs++, field);
            }
    }
    while (inputs >= 0 && beh->GetInputParameterCount() > inputs)
        ctx.Context->DestroyObject(beh->RemoveInputParameter(inputs));
    while (outputs >= 0 && beh->GetOutputParameterCount() > outputs)
        ctx.Context->DestroyObject(beh->RemoveOutputParameter(outputs));
    return CK_OK;
}

static MUPropertyBinding GetBinding(const XString &name)
{
    if (name == "World Position")
        return MU_POSITION;
    if (name == "World Orientation")
        return MU_ROTATION;
    if (name == "Local Scale")
        return MU_SCALE;
    if (name == "Local Position")
        return MU_LOCAL_POSITION;
    if (name == "Local Orientation")
        return MU_LOCAL_ROTATION;
    if (name == "World Scale")
        return MU_WORLD_SCALE;
    if (name == "Animations")
        return MU_ANIMATIONS;
    if (name == "Visibility")
        return MU_VISIBILITY;
    if (name == "Rectangle")
        return MU_RECTANGLE;
    if (name == "Attenuation")
        return MU_ATTENUATION;
    if (name == "Color")
        return MU_COLOR;
    if (name == "Range")
        return MU_RANGE;
    if (name == "Ambient")
        return MU_AMBIENT;
    if (name == "Diffuse")
        return MU_DIFFUSE;
    if (name == "Specular")
        return MU_SPECULAR;
    if (name == "Emissive")
        return MU_EMISSIVE;
    if (name == "Specular Power")
        return MU_POWER;
    if (name == "Blend Mode")
        return MU_BLEND;
    if (name == "BlendModes")
        return MU_BLEND;
    return MU_VALUE;
}

static void WritePrediction(CKStateChunk *chunk, const MUProperty &property)
{
    const MUPredictionSettings &p = property.Settings;
    if (property.Type == CKPGUID_VECTOR || property.Type == CKPGUID_QUATERNION)
    {
        chunk->WriteInt(p.MinSend);
        chunk->WriteInt(p.MaxSend);
        chunk->WriteFloat(p.Threshold);
        chunk->WriteFloat(p.ToleranceMin);
        chunk->WriteFloat(p.ToleranceMax);
        if (property.Type == CKPGUID_VECTOR)
        {
            chunk->WriteFloat(p.MediumAngle);
            chunk->WriteFloat(p.LargeAngle);
        }
        chunk->WriteFloat(p.FollowSpeed);
        chunk->WriteInt(p.MaxWait);
    }
    else if (property.Type == CKGUID(0x478F3846, 0x2A084017))
    {
        chunk->WriteInt(p.MaxSend);
        chunk->WriteInt(p.MaxWait);
    }
}

static void ReadPrediction(CKStateChunk *chunk, MUProperty &property, int version)
{
    MUPredictionSettings &p = property.Settings;
    if (property.Type == CKPGUID_VECTOR || property.Type == CKPGUID_QUATERNION)
    {
        p.MinSend = chunk->ReadInt();
        p.MaxSend = chunk->ReadInt();
        p.Threshold = chunk->ReadFloat();
        p.ToleranceMin = chunk->ReadFloat();
        p.ToleranceMax = chunk->ReadFloat();
        if (property.Type == CKPGUID_VECTOR)
        {
            p.MediumAngle = chunk->ReadFloat();
            p.LargeAngle = chunk->ReadFloat();
        }
        p.FollowSpeed = chunk->ReadFloat();
        if (version >= 117)
            p.MaxWait = chunk->ReadInt();
    }
    else if (property.Type == CKGUID(0x478F3846, 0x2A084017))
    {
        p.MaxSend = chunk->ReadInt();
        if (version >= 117)
            p.MaxWait = chunk->ReadInt();
    }
    else if (property.Type == CKGUID(0x5BFA474D, 0x19E60236))
        chunk->ReadInt();
}

CKStateChunk *CKMultiuserManager::SaveData(CKFile *file)
{
    if (!m_Classes.Size())
        return NULL;
    CKStateChunk *chunk = CreateCKStateChunk(117, file);
    if (!chunk)
        return NULL;
    chunk->StartWrite();
    chunk->WriteIdentifier(117);
    chunk->WriteFloat(m_PredictionPeriod);
    int count = 0;
    for (int i = 0; i < m_Classes.Size(); ++i)
        if (m_Classes[i].ID >= count)
            count = m_Classes[i].ID + 1;
    chunk->WriteInt(count);
    for (int i = 0; i < count; ++i)
    {
        const MUClass *item = GetClass(i);
        chunk->WriteString(item ? (CKSTRING)item->Name.CStr() : NULL);
        if (!item)
            continue;
        chunk->WriteByte(item->Flags);
        chunk->WriteGuid(item->ObjectType);
        chunk->WriteInt(item->Properties.Size());
        for (int j = 0; j < item->Properties.Size(); ++j)
        {
            const MUProperty &field = item->Properties[j];
            chunk->WriteString((CKSTRING)field.Name.CStr());
            chunk->WriteGuid(field.Type);
            chunk->WriteInt(field.Binding != MU_VALUE);
            chunk->WriteInt(field.Predict ? 3 : field.Unreliable ? 2 : 1);
            if (field.Predict)
                WritePrediction(chunk, field);
        }
    }
    chunk->CloseChunk();
    return chunk;
}

static void ReadName(CKStateChunk *chunk, XString &name)
{
    char *text = NULL;
    int size = chunk->ReadString(&text);
    if (text)
    {
        if (size > 0 && memchr(text, 0, size))
            name = text;
        CKDeletePointer(text);
    }
}

CKERROR CKMultiuserManager::LoadData(CKStateChunk *chunk, CKFile *file)
{
    if (!chunk)
        return CKERR_INVALIDPARAMETER;
    chunk->StartRead();
    int version = 117;
    while (version >= 111 && !chunk->SeekIdentifier(version))
        --version;
    if (version < 111)
        return CK_OK;
    float period = version >= 115 ? chunk->ReadFloat() : m_PredictionPeriod;
    int count = chunk->ReadInt();
    if (count < 0 || count > 65536 || !(period > 0))
        return CKERR_INVALIDPARAMETER;
    XArray<int> remap;
    remap.Resize(count);
    XClassArray<MUClass> classes = m_Classes;
    int next = 0;
    for (int i = 0; i < count; ++i)
    {
        MUClass item;
        remap[i] = -1;
        ReadName(chunk, item.Name);
        if (!item.Name.Length())
            continue;
        if (version >= 112)
            item.Flags = chunk->ReadByte();
        if (version < 114)
            chunk->ReadGuid();
        if (version == 113)
            chunk->ReadGuid();
        item.ObjectType = chunk->ReadGuid();
        int fields = chunk->ReadInt();
        if (fields < 0 || fields > 32)
            return CKERR_INVALIDPARAMETER;
        for (int j = 0; j < fields; ++j)
        {
            MUProperty field;
            ReadName(chunk, field.Name);
            field.Type = chunk->ReadGuid();
            if (chunk->ReadInt())
            {
                field.Binding = GetBinding(field.Name);
                if (field.Binding == MU_VALUE)
                    return CKERR_INVALIDPARAMETER;
            }
            int mode = chunk->ReadInt();
            field.Predict = mode == 3;
            field.Unreliable = mode == 2;
            if (field.Predict && version >= 116)
                ReadPrediction(chunk, field, version);
            item.Properties.PushBack(field);
        }
        for (int j = 0; j < classes.Size(); ++j)
            if (classes[j].Name == item.Name)
                remap[i] = classes[j].ID;
        if (remap[i] >= 0)
            continue;
        while (GetClass(next))
            ++next;
        item.ID = next++;
        remap[i] = item.ID;
        classes.PushBack(item);
    }
    CKERROR error = SetClasses(classes);
    if (error != CK_OK)
        return error;
    m_PredictionPeriod = period;
    if (file && count)
        file->RemapManagerInt(MULTIUSER_MANAGER_GUID, remap.Begin(), count);
    return CK_OK;
}
