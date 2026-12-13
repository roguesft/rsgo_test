/*
 * Copyright (2026) Rogue <roguesft@proton.me>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *
 */

/* This is totally reverse-engineered code and may be wrong */

#include "tier0/platform.h"
#include "tier1/keyvalues.h"
#include "tier1/utlstring.h"
#include "matchextensions.h"
#include "matchmaking/imatchframework.h"
#include "fmtstr.h"
#include "tier1/utlobjectreference.h"

enum MatchSessionState_t
{
    STATE_INIT,
    STATE_SEARCHING,
    STATE_WAITING_LOBBY_DATA_AND_PING,
    STATE_RUNNING,
    STATE_DONE
};

class CSysSessionHost {};

extern IMatchEventsSubscription* g_pMatchEventsSubscription;
extern IMatchSession* g_pMatchSession;
extern IMatchSystem* g_pMatchSystem;
extern IMatchTitle* g_pIMatchTitle;
extern IMatchTitleGameSettingsMgr* g_pIMatchTitleGameSettingsMgr;

ConVar cl_session( "cl_session", "", FCVAR_USERINFO | FCVAR_HIDDEN | FCVAR_SERVER_CAN_EXECUTE | FCVAR_DEVELOPMENTONLY );

void MatchSession_PrepareClientForConnect( KeyValues *pSettings, uint64 uiReservationCookieOverride )
{
    char chSession[64];
    sprintf( chSession, "$%llx", uiReservationCookieOverride ? uiReservationCookieOverride : g_pMatchFramework->GetMatchSession()->GetSessionSystemData()->GetUint64( "xuidReserve", 0ull ) );
    cl_session.SetValue( chSession );

    g_pMatchFramework->GetMatchTitle()->PrepareClientForConnect( pSettings );
}

void MatchSession_BroadcastSessionSettingsUpdate( KeyValues *pUpdateDeletePackage )
{
    KeyValues *notify = new KeyValues( "OnMatchSessionUpdate" );
    notify->SetString( "state", "updated" );

    if ( KeyValues *kvUpdate = pUpdateDeletePackage->FindKey( "update" ) )
        notify->AddSubKey( kvUpdate->MakeCopy() );
    if ( KeyValues *kvDelete = pUpdateDeletePackage->FindKey( "delete" ) )
        notify->AddSubKey( kvDelete->MakeCopy() );

    g_pMatchEventsSubscription->BroadcastEvent( notify );
}

class CMatchSessionOfflineCustom : public IMatchSession
{
public:
    CMatchSessionOfflineCustom(KeyValues *pSettings);
    CMatchSessionOfflineCustom() {}
    virtual ~CMatchSessionOfflineCustom();

    // Get an internal pointer to session system-specific data
    virtual KeyValues * GetSessionSystemData();

    // Get an internal pointer to session settings
    virtual KeyValues * GetSessionSettings();

    // Update session settings, only changing keys and values need
    // to be passed and they will be updated
    virtual void UpdateSessionSettings( KeyValues *pSettings );

    // Issue a session command
    virtual void Command( KeyValues *pCommand );

    virtual void OnEvent(KeyValues *pEvent);

    void DebugPrint();
    void Destroy();

    void InitializeGameSettings();

    bool IsAnotherSessionJoinable(char *pszAnotherSessionInfo);

    void Update();
    void UpdateTeamProperties(KeyValues *pTeamProperties);
private:
    MatchSessionState_t m_eState;
    bool m_bExpectingServerReload;

    CSysSessionHost *m_pSysSession;

    KeyValues *m_pSettings;
    CUtlReference<KeyValues> m_autodelete_pSettings;
};


CMatchSessionOfflineCustom::CMatchSessionOfflineCustom(KeyValues *pSettings)
{
    m_eState = STATE_INIT;
    m_bExpectingServerReload = false;
    m_pSysSession = NULL;

    m_autodelete_pSettings = m_pSettings;

    Msg("session_offline(%p) created\n", this);

    DevMsg("Created CMatchSessionOfflineCustom:\n");

    InitializeGameSettings();
}

CMatchSessionOfflineCustom::~CMatchSessionOfflineCustom()
{
}

void CMatchSessionOfflineCustom::Command(KeyValues* pCommand)
{
    if (!pCommand)
        return;

    const char* szCommand = pCommand->GetName();

    if (!szCommand)
        return;

    DevMsg("session_offline(%p) command %s\n", this, szCommand);

    if (!V_stricmp(szCommand, "MakeOnline"))
    {
        if (m_eState >= STATE_RUNNING)
            return;

        if (m_pSysSession)
            return;

        if (g_pMatchExtensions->GetIVEngineClient()->IsConnected())
            return;

        Msg("Converting offline session to online session...\n");

        unsigned char encryptionCookie[8];

        for (int i = 0; i < sizeof(encryptionCookie); ++i)
            encryptionCookie[i] = RandomInt(1, 0xFE);

        m_pSysSession = new CSysSessionHost(m_pSettings);

        m_pSysSession->m_ullCrypt = *reinterpret_cast<uint64*>(encryptionCookie);

        KeyValues* pEvent = new KeyValues("OnMatchSessionUpdate", "state", "makeonline", "makeonlinestate", "starting");

        g_pMatchEventsSubscription->BroadcastEvent(pEvent);
        return;
    }

    if (!V_stricmp(szCommand, "Start") || !V_stricmp(szCommand, "StartListenServer"))
    {
        if (m_eState >= STATE_RUNNING)
            return;

        m_eState = STATE_RUNNING;

        OnGamePrepareLobbyForGame(this);

        KeyValues* pUpdate = new KeyValues("update", "server", "listen");

        UpdateSessionSettings(pUpdate);
        pUpdate->deleteThis();

        KeyValues* pProfileEvent = new KeyValues("OnProfilesWriteOpportunity", "reason", "sessionstart");

        g_pMatchFramework->GetEventsSubscription()->BroadcastEvent(pProfileEvent);

        if (pCommand->GetInt("panorama", 0))
        {
            m_pSettings->SetString("options/play", "dontmodifylocalsession");
        }

        const bool bSuccess =
        g_pMatchFramework->GetMatchTitle()->StartServer(m_pSettings);

        if (!bSuccess)
        {
            Warning("Failed to start server map!\n");
            KeyValues* pError = new KeyValues("OnMatchSessionUpdate", "state", "error", "error", "nomap");

            g_pMatchEventsSubscription->BroadcastEvent(pError);
        }

        Msg("Succeeded in starting server map!\n");

        if (pCommand->GetInt("panorama", 0))
        {
            KeyValues* pCloseEvent = new KeyValues("mmF->CloseSession");
            g_pMatchEventsSubscription->BroadcastEvent(pCloseEvent);
        }

        return;
    }

    if (!V_stricmp(szCommand, "QueueConnect"))
    {
        const char* szAddress =
        pCommand->GetString("adronline", "0.0.0.0");

        const uint64 reservationId =
        pCommand->GetUint64("reservationid", 0);

        const bool bAutoCloseSession =
        pCommand->GetInt("auto_close_session", 0) != 0;

        if (bAutoCloseSession)
        {
            m_eState = STATE_RUNNING;

            MatchSession_PrepareClientForConnect(m_pSettings, reservationId);

            g_pMatchFramework->GetMatchTitle()->OnClientConnect();

            g_pMatchExtensions->m_exts.m_pINetSupport->OnClientReservation(reservationId, 0);

            char szConnectCommand[MAX_PATH];

            V_snprintf(szConnectCommand, sizeof(szConnectCommand), "connect %s", szAddress);

            g_pMatchExtensions->m_exts.m_pIVEngineClient->ClientCmd(szConnectCommand);
            return;
        }
    }

    CUtlVector<KeyValues*> arrPlayersUpdated;

    const int numPlayers = m_pSettings->GetInt("members/numPlayers", 0);

    arrPlayersUpdated.EnsureCapacity(numPlayers);

    g_pMatchFramework->GetMatchTitle()->ProcessSessionCommand(pCommand, GetSessionSystemData(), m_pSettings, arrPlayersUpdated);

    for (int i = 0; i < arrPlayersUpdated.Count(); ++i)
    {
        KeyValues* pPlayer = arrPlayersUpdated[i];

        if (!pPlayer)
            continue;

        KeyValues* pEvent = new KeyValues("OnPlayerUpdated");

        pEvent->SetUint64("xuid", pPlayer->GetUint64("xuid", 0));

        g_pMatchEventsSubscription->BroadcastEvent(pEvent);
    }

    KeyValues* pCommandCopy = pCommand->MakeCopy();

    char szEventName[MAX_PATH];

    V_snprintf(szEventName, sizeof(szEventName), "Command::%s", szCommand);

    pCommandCopy->SetName(szEventName);

    g_pMatchEventsSubscription->BroadcastEvent(pCommandCopy);
}

void CMatchSessionOfflineCustom::DebugPrint()
{
    DevMsg("CMatchSessionOfflineCustom [ state=%d ]\n", m_eState);
}

void CMatchSessionOfflineCustom::Destroy()
{
    delete this;
}

uint64 CMatchSessionOfflineCustom::GetSessionID()
{
    return 0;
}

KeyValues* CMatchSessionOfflineCustom::GetSessionSettings()
{
    return m_pSettings;
}

KeyValues *CMatchSessionOfflineCustom::GetSessionSystemData()
{
    return NULL;
}

void CMatchSessionOfflineCustom::InitializeGameSettings()
{
    KeyValues *kv = m_pSettings->FindKey("system", true);
    kv->SetString("network", "offline");
    kv->SetString("access", "public");

    kv = m_pSettings->FindKey("options", true);
    kv->SetString("server", "listen");

    KeyValues *members = m_pSettings->FindKey("members", true);
    members->SetInt("numMachines", 1);
    members->SetInt("numPlayers", 1);
    members->SetInt("numSlots", 1);

    KeyValues *machine = members->FindKey("machine0", true);
    machine->SetInt("numPlayers", 1);
    machine->SetInt("ping", 0);
}


bool CMatchSessionOfflineCustom::IsAnotherSessionJoinable(char *pszAnotherSessionInfo)
{
    return true;
}

void CMatchSessionOfflineCustom::OnEvent(KeyValues* pEvent)
{
    const char* event = pEvent->GetName();

    if (!V_stricmp(event, "OnEngineClientSignonStatePrepareChange"))
    {
        const char* reason = pEvent->GetString("reason", "");

        if (!V_stricmp(reason, "reload"))
            m_bExpectingServerReload = true;

        else if (!V_stricmp(reason, "load"))
        {
            const char* level = g_pMatchExtensions->m_exts.m_pIVEngineClient->GetLevelName();
            if (level && *level && g_pMatchExtensions->m_exts.m_pIVEngineClient->IsInGame())
                m_bExpectingServerReload = true;
        }

        return;
    }

    if (!V_stricmp(event, "OnEngineClientSignonStateChange"))
    {
        int oldState = pEvent->GetInt("old", 0);
        int newState = pEvent->GetInt("new", 0);

        if (oldState > 1 && newState < 2)
        {
            if (m_bExpectingServerReload)
            {
                m_bExpectingServerReload = false;
                return;
            }

            g_pMatchEventsSubscription->BroadcastEvent(new KeyValues("mmF->CloseSession"));
        }

        return;
    }

    if (!V_stricmp(event, "OnEngineEndGame"))
    {
        g_pMatchExtensions->m_exts.m_pIVEngineClient->ClientCmd_Unrestricted("disconnect");
        g_pMatchEventsSubscription->BroadcastEvent(new KeyValues("mmF->CloseSession"));

        return;
    }

    if (V_stricmp(event, "mmF->SysSessionUpdate"))
        return;

    if (!m_pSysSession)
        return;

    if (m_pSysSession != pEvent->GetPtr("syssession", nullptr))
        return;

    if (m_eState > 1)
    {
        m_pSysSession->Close();
        m_pSysSession = nullptr;

        g_pMatchEventsSubscription->BroadcastEvent(new KeyValues("OnMatchSessionUpdate","state", "makeonline", "makeonlinestate", "discarded"));

        return;
    }

    const char* error = pEvent->GetString("error", nullptr);

    if (error)
    {
        m_pSysSession->Close();
        m_pSysSession = nullptr;
        g_pMatchEventsSubscription->BroadcastEvent(new KeyValues("OnMatchSessionUpdate", "state", "makeonline", "makeonlinestate", error));

        return;
    }

    KeyValues* settings = new KeyValues("ExtendedSettings");
    settings->SetString("state", "lobby");
    settings->SetUint64("crypt", m_pSysSession->m_ullCrypt);
    settings->AddSubKey(m_pSettings);

    CSysSessionHost* host = m_pSysSession;

    m_pSettings = nullptr;
    m_autodelete_pSettings = nullptr;
    m_pSysSession = nullptr;

    CMatchFramework::SetCurrentMatchSession(g_pMatchFramework, nullptr);
    Update();

    KeyValues* command = new KeyValues("makeonline", "migrate", "host>client", "event", "suppressed");

    command->SetUint64("xuid", steamapicontext->m_pSteamUser->GetSteamID().ConvertToUint64());

    host->Migrate(command);

    CSysSessionClient* client = new CSysSessionClient(host, m_pSettings);
    host->Close();
    command->SetString("migrate", "client>host");
    // client->Migrate(command);
    settings->SetString("migrate", "fullpostinit");
    // new CMatchSessionOnlineHost(client, settings);
    // g_pMatchEventsSubscription->BroadcastEvent(new KeyValues("OnMatchSessionUpdate", "state", "makeonline", "makeonlinestate", "ok"));
}

void CMatchSessionOfflineCustom::OnGamePrepareLobbyForGame()
{
    CUtlVector<KeyValues*> arrPlayersUpdated;
    int numPlayers = m_pSettings->GetInt("members/numPlayers", 0);

    arrPlayersUpdated.SetCount(numPlayers);
/*
    g_pMatchFramework->GetPlayers(m_pSettings, arrPlayersUpdated.Base());

    for (int i = 0; i < arrPlayersUpdated.Count(); i++)
    {
        KeyValues* player = arrPlayersUpdated[i];

        if (player == nullptr)
            break;

        KeyValues* event = new KeyValues("OnPlayerUpdated");

        uint64 xuid = player->GetUint64("xuid", 0);

        event->SetUint64("xuid", xuid);

        g_pMatchEventsSubscription->OnEvent(event);
    }*/

    MatchSession_PrepareClientForConnect(m_pSettings, 0);
}

void CMatchSessionOfflineCustom::Update()
{
    if (m_eState == STATE_INIT)
    {
        m_eState = STATE_CONFIG;
        KeyValues* kv = new KeyValues("OnMatchSessionUpdate", "state", "ready", "transition", "offlineinit");
        g_pMatchEventsSubscription->FireGameEvent(kv);
    }

    // TODO; CSysSessionClient/CSysSessionHost implementation - rogue
    // if (m_pSysSession == nullptr)
    //     return;
    //
    // m_pSysSession->Update();
}

void CMatchSessionOfflineCustom::UpdateSessionSettings(KeyValues* pSettings)
{
    if (pSettings == nullptr || m_pSettings == nullptr)
        return;

    auto* pMatchFramework = g_pMatchFramework->GetMatchFramework();

    pMatchFramework->UpdateSessionSettings(m_pSettings, pSettings);

    KeyValues::MergeFrom(m_pSettings, pSettings, MERGE_KV_ALL);

    DevMsg("CMatchSessionOfflineCustom::UpdateSessionSettings\n");

    CKeyValuesDumpContextAsDevMsg ctx;
    ctx.m_nDeveloperLevel = 1;

    KeyValues::Dump(m_pSettings, &ctx, 0);
    MatchSession_BroadcastSessionSettingsUpdate(pSettings);
}


void CMatchSessionOfflineCustom::UpdateTeamProperties(KeyValues *pTeamProperties)
{
    return;
}

CMatchSessionOfflineCustom s_MatchSession;
IMatchSession* g_pMatchSession = &s_MatchSession;
