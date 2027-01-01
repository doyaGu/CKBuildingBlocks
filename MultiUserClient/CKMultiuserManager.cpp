#include "CKAll.h"

#include "CKMultiuserManager.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int MultiuserTimeString(CKParameter *parameter, char *text, CKBOOL read)
{
    if (!parameter)
        return 0;
    MultiuserTime value = {0, 0};
    if (read)
    {
        int days, hours, minutes, seconds, ms;
        if (text && sscanf(text, "%dd %dh %dm %ds %dms", &days, &hours, &minutes, &seconds, &ms) == 5)
        {
            double time = hours * 3600000.0 + minutes * 60000.0 + seconds * 1000.0 + ms;
            // A period is four hours. The endpoint belongs to the previous period.
            double periods = time > 0 ? ceil(time / 14400000.0) - 1 : 0;
            double count = days * 6.0 + periods;
            if (count >= -2147483648.0 && count <= 2147483647.0)
            {
                value.Periods = (int)count;
                value.Milliseconds = (float)(time - periods * 14400000.0);
            }
        }
        parameter->SetValue(&value, sizeof(value));
        return 0;
    }
    parameter->GetValue(&value);
    int time = (int)value.Milliseconds;
    char result[96];
    sprintf(result, "%dd %dh %dm %ds %dms", value.Periods / 6, (value.Periods % 6) * 4 + time / 3600000,
            time / 60000 % 60, time / 1000 % 60, time % 1000);
    if (text)
        strcpy(text, result);
    return (int)strlen(result) + 1;
}

CKERROR MURegisterTypes(CKContext *context)
{
    CKParameterManager *pm = context->GetParameterManager();
    pm->RegisterNewEnum(
        CKPGUID_MUERROR, "Multiuser Error",
        "OK=0,Cannot Create More Sessions=1,Session Full=2,Session Need Password=3,Invalid Session Password=4,"
        "Already In A Session=5,Must Be In A Session=6,Not Master User=7,Session Locked=8,"
        "Command Already Pending=9,Unknown Session=10,Unknown Session Type=11,Internal Error=12");
    CKParameterTypeDesc type;
    type.Guid = CKPGUID_MUTIME;
    type.TypeName = "Multiuser Time";
    type.DefaultSize = sizeof(MultiuserTime);
    type.StringFunction = MultiuserTimeString;
    return pm->RegisterParameterType(&type);
}

CKERROR MUReleaseTypes(CKContext *context)
{
    CKParameterManager *pm = context->GetParameterManager();
    pm->UnRegisterParameterType(CKPGUID_MUTIME);
    pm->UnRegisterParameterType(CKPGUID_MUERROR);
    return CK_OK;
}

CKMultiuserManager::CKMultiuserManager(CKContext *context)
    : CKBaseManager(context, MULTIUSER_MANAGER_GUID, "Multiuser Manager"), m_ClassEditor(NULL),
      m_PredictionPeriod(50.0f), m_Module(NULL)
{
    context->RegisterNewManager(this);
    CKParameterManager *pm = context->GetParameterManager();
    pm->RegisterNewEnum(CKPGUID_MUCLASS, "Multiuser Class", "None=-1");
    pm->RegisterNewEnum(CKPGUID_MUSTATE, "Multiuser Session State",
                        "Not In Session=0,Entering Session=1,In Session=2,Leaving Session=3");
}

CKMultiuserManager *CKMultiuserManager::GetManager(CKContext *context)
{
    return (CKMultiuserManager *)context->GetManagerByGuid(MULTIUSER_MANAGER_GUID);
}

void CKMultiuserManager::SetConnection(int id, MUConnection *connection)
{
    for (int i = 0; i < m_Connections.Size(); ++i)
        if (m_Connections[i].id == id)
        {
            if (connection)
                m_Connections[i].connection = connection;
            else
                m_Connections.RemoveAt(i);
            return;
        }
    if (connection)
    {
        Entry item = {id, connection};
        m_Connections.PushBack(item);
    }
}

MUConnection *CKMultiuserManager::GetConnection(CKBehavior *beh)
{
    int id = 0;
    beh->GetInputParameterValue(0, &id);
    for (int i = 0; i < m_Connections.Size(); ++i)
        if (m_Connections[i].id == id)
            return m_Connections[i].connection;
    return NULL;
}

MUConnection *MUGetConnection(const CKBehaviorContext &behcontext)
{
    CKMultiuserManager *manager = CKMultiuserManager::GetManager(behcontext.Context);
    return manager ? manager->GetConnection(behcontext.Behavior) : NULL;
}

int MUFail(CKBehavior *beh, int output, int result)
{
    for (int i = 0; i < beh->GetInputCount(); ++i)
        beh->ActivateInput(i, FALSE);
    beh->ActivateOutput(output);
    return result;
}

void MUConnection::ReadSessionParameters(CKBehavior *beh, int first)
{
    for (int i = first; i < beh->GetOutputParameterCount(); ++i)
    {
        CKParameterOut *output = beh->GetOutputParameter(i);
        if (output)
            ReadSessionParameter(output);
    }
}

static void SessionError(CKBehavior *beh, MUCommand command, int error)
{
    if (command == MU_CREATE)
    {
        int zero = 0;
        beh->SetOutputParameterValue(0, &zero);
        beh->SetOutputParameterValue(1, &zero);
    }
    beh->SetOutputParameterValue(command == MU_CREATE ? 2 : command == MU_JOIN ? 1 : 0, &error);
    beh->ActivateOutput(command == MU_CREATE || command == MU_JOIN ? 2 : 1);
}

int MUSessionCommand(const CKBehaviorContext &behcontext, MUCommand command)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    bool entering = command == MU_CREATE || command == MU_JOIN;
    if (!connection)
    {
        if (command == MU_CREATE)
            SessionError(beh, command, 12);
        return MUFail(beh, entering ? 2 : 1);
    }
    MUCommand request = command;
    if (beh->IsInputActive(0))
    {
        beh->ActivateInput(0, FALSE);
        int error = 0;
        if (entering && connection->GetState() != MU_OUT)
            error = 5;
        else if (!entering && connection->GetState() != MU_IN)
            error = 6;
        else if ((command == MU_LOCK || command == MU_UNLOCK) && !connection->IsMaster())
            error = 7;
        else
        {
            if (command == MU_LEAVE && !connection->IsMaster())
                request = MU_LEAVE_CLIENT;
            error = connection->StartCommand(request, beh);
        }
        if (error)
        {
            SessionError(beh, command, error);
            return CKBR_OK;
        }
        if (command == MU_LEAVE)
        {
            CKBOOL wait = TRUE;
            beh->GetLocalParameterValue(1, &wait);
            if (!wait)
            {
                beh->ActivateOutput(0);
                return CKBR_OK;
            }
            int id = request;
            beh->SetLocalParameterValue(0, &id);
        }
    }
    else
    {
        if (command == MU_LEAVE)
        {
            int id = 0;
            beh->GetLocalParameterValue(0, &id);
            if (id != MU_LEAVE && id != MU_LEAVE_CLIENT)
            {
                SessionError(beh, command, 12);
                return CKBR_OK;
            }
            request = (MUCommand)id;
        }
        const MUAnswer *answer = connection->GetAnswer(request);
        if (!answer)
        {
            SessionError(beh, command, 12);
            return CKBR_OK;
        }
        if (answer->State != MU_PENDING)
        {
            if (answer->State == MU_FAILURE)
                SessionError(beh, command, entering ? answer->Error : 12);
            else if (answer->State == MU_SUCCESS)
            {
                int zero = 0;
                if (command == MU_CREATE)
                {
                    int session = (unsigned short)answer->Session, players = (unsigned short)answer->MaxPlayers;
                    beh->SetOutputParameterValue(0, &session);
                    beh->SetOutputParameterValue(1, &players);
                    beh->SetOutputParameterValue(2, &zero);
                }
                else if (command == MU_JOIN)
                {
                    int master = (unsigned short)answer->Master;
                    beh->SetOutputParameterValue(0, &master);
                    beh->SetOutputParameterValue(1, &zero);
                    connection->ReadSessionParameters(beh, 2);
                }
                else
                    beh->SetOutputParameterValue(0, &zero);
                beh->ActivateOutput(0);
            }
            else
                return CKBR_GENERICERROR;
            // Join reports a generic status even after activating Joined.
            bool joined = command == MU_JOIN && answer->State == MU_SUCCESS;
            connection->EndCommand(request, beh);
            return joined ? CKBR_GENERICERROR : CKBR_OK;
        }
    }
    beh->ActivateOutput(entering ? 1 : 2);
    return CKBR_ACTIVATENEXTFRAME;
}

int MUUserEvent(const CKBehaviorContext &behcontext, MUEvent event)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    if (!connection)
        return MUFail(beh, 0);
    if (beh->IsInputActive(1))
    {
        beh->ActivateInput(1, FALSE);
        beh->ActivateOutput(0);
        return CKBR_OK;
    }
    if (connection->GetState() != MU_IN)
        return MUFail(beh, 0, CKBR_OK);
    if (event == MU_OUTGOING)
    {
        beh->ActivateInput(0, FALSE);
        beh->ActivateInput(2, FALSE);
    }
    else
        beh->ActivateInput(beh->IsInputActive(0) ? 0 : 2, FALSE);
    int id = 0;
    XString name;
    if (!connection->NextUser(event, id, name))
        return CKBR_ACTIVATENEXTFRAME;
    id = (unsigned short)id;
    beh->SetOutputParameterValue(0, &id);
    if (event != MU_OUTGOING)
        beh->SetOutputParameterValue(1, (void *)name.CStr(), name.Length() + 1);
    beh->ActivateOutput(1);
    return CKBR_OK;
}

int MUSend(const CKBehaviorContext &behcontext, CKBOOL array, CKBOOL list)
{
    CKBehavior *beh = behcontext.Behavior;
    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0);
    MUConnection *connection = MUGetConnection(behcontext);
    if (!connection)
        return CKBR_GENERICERROR;
    if (connection->GetState() != MU_IN)
        return CKBR_OK;
    if (list)
    {
        CKDataArray *users = (CKDataArray *)beh->GetInputParameterObject(2);
        if (!users || !users->GetColumnCount() || !users->GetRowCount() ||
            users->GetColumnType(0) != CKARRAYTYPE_INT)
            return CKBR_GENERICERROR;
    }
    if (array && !beh->GetInputParameterObject(3))
        return CKBR_OK;
    connection->Send(beh, array, list);
    return CKBR_OK;
}

int MUWait(const CKBehaviorContext &behcontext, CKBOOL array)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    if (!connection || connection->GetState() != MU_IN)
        return MUFail(beh, 2, connection ? CKBR_OK : CKBR_GENERICERROR);
    int message = -1;
    beh->GetInputParameterValue(1, &message);
    if (beh->IsInputActive(1))
    {
        beh->ActivateInput(1, FALSE);
        connection->Listen(beh, message, FALSE);
        return CKBR_OK;
    }
    if (beh->IsInputActive(0))
    {
        beh->ActivateInput(0, FALSE);
        connection->Listen(beh, message, TRUE);
        return CKBR_OK;
    }
    else if (beh->IsInputActive(2))
        beh->ActivateInput(2, FALSE);
    else
        return CKBR_OK;
    int index = 0;
    beh->GetLocalParameterValue(0, &index);
    if (connection->ReadMessage(beh, message, index, array))
    {
        ++index;
        beh->SetLocalParameterValue(0, &index);
        beh->ActivateOutput(1);
    }
    else
    {
        beh->ActivateOutput(0);
        connection->Listen(beh, message, FALSE);
    }
    return CKBR_OK;
}

CKERROR MUStopListening(const CKBehaviorContext &behcontext)
{
    if (!CKMultiuserManager::GetManager(behcontext.Context))
        return CKBR_GENERICERROR;
    if (behcontext.CallbackMessage == CKM_BEHAVIORDETACH ||
        behcontext.CallbackMessage == CKM_BEHAVIORDEACTIVATESCRIPT)
    {
        MUConnection *connection = MUGetConnection(behcontext);
        if (connection)
        {
            int message = -1;
            behcontext.Behavior->GetInputParameterValue(1, &message);
            connection->Listen(behcontext.Behavior, message, FALSE);
        }
    }
    return CK_OK;
}

int MUObserve(const CKBehaviorContext &behcontext, MUEvent event)
{
    CKBehavior *beh = behcontext.Behavior;
    MUConnection *connection = MUGetConnection(behcontext);
    if (!connection && (event == MU_CREATED || event == MU_DESTROYED) &&
        !behcontext.Context->GetManagerByGuid(VSMANAGER_GUID))
        return CKBR_GENERICERROR;
    if (!connection || connection->GetState() != MU_IN)
        return CKBR_OK;
    if (event != MU_CREATED && event != MU_DESTROYED && !beh->GetInputParameterObject(1))
        return CKBR_OK;
    if (beh->IsInputActive(1))
    {
        beh->ActivateInput(1, FALSE);
        connection->Watch(beh, event, FALSE);
        beh->ActivateOutput(1);
        return CKBR_OK;
    }
    if (beh->IsInputActive(0))
    {
        beh->ActivateInput(0, FALSE);
        if (!connection->Watch(beh, event, TRUE))
        {
            beh->ActivateOutput(1);
            return CKBR_OK;
        }
        beh->ActivateOutput(0);
    }
    else if (beh->GetInputCount() > 2 && beh->IsInputActive(2))
    {
        beh->ActivateInput(2, FALSE);
        connection->NextEvent(beh, event);
    }
    return CKBR_ACTIVATENEXTFRAME;
}

int MUObjectRequest(const CKBehaviorContext &behcontext, MUObjectAction action)
{
    CKBehavior *beh = behcontext.Behavior;
    bool start = beh->IsInputActive(0) != FALSE;
    if (start)
    {
        beh->ActivateInput(0, FALSE);
        beh->ActivateOutput(0);
    }
    MUConnection *connection = MUGetConnection(behcontext);
    CKBeObject *obj = connection ? (CKBeObject *)beh->GetInputParameterObject(1) : NULL;
    int type = -1;
    if (start && action == MU_NEW)
        beh->GetLocalParameterValue(0, &type);
    if (!obj || connection->GetState() != MU_IN || (start && action == MU_NEW && type == -1) ||
        (start && !connection->ObjectCommand(beh, action, obj)))
    {
        beh->ActivateOutput(2);
        return CKBR_OK;
    }
    int local = action == MU_NEW ? 2 : 0;
    float elapsed = 0;
    if (!start)
    {
        int id = 0, status = connection->ObjectStatus(obj, id);
        if (status != 0)
        {
            if (action == MU_NEW && status > 0)
                beh->SetOutputParameterValue(0, &id);
            beh->ActivateOutput(status > 0 ? 1 : 2);
            return CKBR_OK;
        }
        float timeout = 0;
        beh->GetLocalParameterValue(local, &timeout);
        beh->GetLocalParameterValue(local + 1, &elapsed);
        elapsed += behcontext.DeltaTime;
        if (elapsed > timeout)
        {
            beh->ActivateOutput(2);
            return CKBR_OK;
        }
    }
    beh->SetLocalParameterValue(local + 1, &elapsed);
    return CKBR_ACTIVATENEXTFRAME;
}

void CKMultiuserManager::SetPrediction(int type, const char *name, CKBehavior *beh)
{
    int count = beh->GetInputParameterCount();
    if (!name)
        return;
    MUProperty *field = NULL;
    for (int i = 0; i < m_Classes.Size(); ++i)
        if (m_Classes[i].ID == type)
            for (int j = 0; j < m_Classes[i].Properties.Size(); ++j)
                if (m_Classes[i].Properties[j].Name == name)
                    field = &m_Classes[i].Properties[j];
    if (!field || !field->Predict || (count != 2 && count != 7 && count != 9))
        return;

    MUPredictionSettings settings = field->Settings;
    void *values[9];
    int n = 0;
    if (count != 2)
        values[n++] = &settings.MinSend;
    values[n++] = &settings.MaxSend;
    if (count != 2)
    {
        values[n++] = &settings.Threshold;
        values[n++] = &settings.ToleranceMin;
        values[n++] = &settings.ToleranceMax;
        if (count == 9)
        {
            values[n++] = &settings.MediumAngle;
            values[n++] = &settings.LargeAngle;
        }
        values[n++] = &settings.FollowSpeed;
    }
    values[n++] = &settings.MaxWait;
    for (int i = 0; i < n; ++i)
    {
        CKParameter *param = beh->GetInputParameter(i)->GetRealSource();
        if (!param || param->GetDataSize() != sizeof(CKDWORD))
            return;
        param->GetValue(values[i]);
    }
    if (settings.MinSend > 0 && settings.MaxSend >= 0 && settings.MaxWait >= 0)
        field->Settings = settings;
}
