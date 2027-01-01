#include "CKAll.h"

#include "MultiuserConnection.h"

int MultiuserConnection::ReadInput(CKBehavior *b, int index, int v)
{
    b->GetInputParameterValue(index, &v);
    return v;
}

int MultiuserConnection::ReadLocal(CKBehavior *b, int index, int v)
{
    b->GetLocalParameterValue(index, &v);
    return v;
}

XString MultiuserConnection::ReadStringInput(CKBehavior *b, int i)
{
    const char *data = (const char *)b->GetInputParameterReadDataPtr(i);
    return data ? data : "";
}

void MultiuserConnection::SetIntegerOutput(CKBehavior *b, int index, int x)
{
    b->SetOutputParameterValue(index, &x);
}

void MultiuserConnection::SetStringOutput(CKBehavior *b, int index, const XString &s)
{
    b->SetOutputParameterValue(index, s.CStr(), s.Length() + 1);
}

void MultiuserConnection::ActivateListener(CKBehavior *b, int port)
{
    b->ActivateOutput(port);
    b->Activate();
}

CKParameter *MultiuserConnection::GetSource(CKBehavior *b, int index)
{
    CKParameterIn *in = b->GetInputParameter(index);
    return in ? in->GetRealSource() : NULL;
}

int MultiuserConnection::GetValueSize(CKContext *ctx, CKGUID type)
{
    if (type == CKPGUID_STRING)
        return 0;
    if (type == CKPGUID_INT || type == CKPGUID_BOOL || type == CKPGUID_MESSAGE || type == CKPGUID_TIME ||
        type == CKPGUID_FLOAT || type == CKPGUID_ANGLE || type == CKPGUID_PERCENTAGE)
        return 4;
    if (type == CKPGUID_VECTOR || type == CKPGUID_EULERANGLES || type == CKGUID(0x6B455D87, 0x7DC114C6))
        return 12;
    if (type == CKPGUID_2DVECTOR || type == CKPGUID_MUTIME)
        return 8;
    if (type == CKPGUID_QUATERNION || type == CKPGUID_COLOR || type == CKPGUID_RECT)
        return 16;
    if (type == CKPGUID_MATRIX)
        return 64;
    CKParameterManager *pm = ctx->GetParameterManager();
    if (pm->IsDerivedFrom(type, CKPGUID_FLOAT) || pm->IsDerivedFrom(type, CKPGUID_INT))
        return 4;
    return -1;
}

void MultiuserConnection::WriteWords(VNKMessageWriter &w, const void *data, int size)
{
    const uint8_t *ptr = (const uint8_t *)data;
    for (int i = 0; i < size; i += 4)
    {
        uint32_t x;
        memcpy(&x, ptr + i, 4);
        w.Dword(x);
    }
}

VNKByteArray MultiuserConnection::ReadWords(VNKMessageReader &r, int size)
{
    VNKByteArray value;
    value.Resize(size);
    for (int i = 0; i < size; i += 4)
    {
        uint32_t x = r.Dword();
        memcpy(value.Begin() + i, &x, 4);
    }
    return value;
}

void MultiuserConnection::WriteParameter(VNKMessageWriter &w, CKParameter *p)
{
    if (!p)
        return;
    if (p->GetGUID() == CKPGUID_STRING || p->GetParameterClassID())
    {
        int n = p->GetStringValue(NULL);
        if (n <= 0 || n > 65535)
        {
            w.String("");
            return;
        }
        XArray<char> buf;
        buf.Resize(n + 1);
        buf[n] = 0;
        p->GetStringValue(buf.Begin());
        w.String(buf.Begin());
        return;
    }
    int size = GetValueSize(p->GetCKContext(), p->GetGUID());
    if (size < 1 || size != p->GetDataSize())
        throw VNKInvalidMessage();
    WriteWords(w, p->GetReadDataPtr(), size);
}

void MultiuserConnection::ReadParameter(VNKMessageReader &r, CKParameter *p)
{
    if (!p || !r.Remaining())
        return;
    if (p->GetGUID() == CKPGUID_STRING || p->GetParameterClassID())
    {
        XString s = r.String();
        p->SetStringValue((CKSTRING)s.CStr());
        return;
    }
    int size = GetValueSize(p->GetCKContext(), p->GetGUID());
    if (size < 1 || size != p->GetDataSize())
        throw VNKInvalidMessage();
    VNKByteArray v = ReadWords(r, size);
    p->SetValue(v.Begin(), size);
}

void MultiuserConnection::WriteArray(VNKMessageWriter &w, CKBehavior *b)
{
    CKDataArray *a = (CKDataArray *)b->GetInputParameterObject(3);
    if (!a)
        return;
    int first = std::max(0, ReadInput(b, 4)), last = ReadInput(b, 5, -1), col = std::max(0, ReadInput(b, 6)),
        end = ReadInput(b, 7, -1);
    if (last < 0 || last >= a->GetRowCount())
        last = a->GetRowCount() - 1;
    if (end < 0 || end >= a->GetColumnCount())
        end = a->GetColumnCount() - 1;
    if (first > last || col > end || last - first >= 65535 || end - col >= 65535)
        throw VNKInvalidMessage();
    w.Word(uint16_t(last - first + 1));
    w.Word(uint16_t(end - col + 1));
    for (int i = first; i <= last; ++i)
        for (int j = col; j <= end; ++j)
        {
            switch (a->GetColumnType(j))
            {
            case CKARRAYTYPE_INT:
            case CKARRAYTYPE_FLOAT:
            {
                uint32_t v = 0;
                a->GetElementValue(i, j, &v);
                w.Dword(v);
                break;
            }
            case CKARRAYTYPE_STRING:
            {
                char *s = NULL;
                a->GetElementValue(i, j, &s);
                w.String(s ? s : "");
                break;
            }
            default:
            {
                char s[4096] = {};
                a->GetElementStringValue(i, j, s, sizeof(s));
                w.String(s);
                break;
            }
            }
        }
}

void MultiuserConnection::ReadArray(VNKMessageReader &r, CKBehavior *b)
{
    CKDataArray *a = (CKDataArray *)b->GetInputParameterObject(2);
    if (!a)
        return;
    int rows = r.Word(), cols = r.Word(), first = ReadInput(b, 3);
    if (!rows || !cols || first < 0 || first > a->GetColumnCount() - cols || size_t(rows) * cols > r.Remaining())
        throw VNKInvalidMessage();
    int base = ReadInput(b, 4) ? a->GetRowCount() : 0;
    for (int i = 0; i < rows; ++i)
    {
        if (base + i >= a->GetRowCount())
            a->AddRow();
        for (int j = first; j < first + cols; ++j)
        {
            int type = a->GetColumnType(j);
            if (type == CKARRAYTYPE_INT || type == CKARRAYTYPE_FLOAT)
            {
                uint32_t v = r.Dword();
                a->SetElementValue(base + i, j, &v);
            }
            else
            {
                XString value = r.String();
                a->SetElementStringValue(base + i, j, (CKSTRING)value.CStr());
            }
        }
    }
}
