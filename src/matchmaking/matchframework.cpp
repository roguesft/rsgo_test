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

#include "matchmaking/imatchframework.h"
#include "matchmaking/imatchtitle.h"
#include "matchextensions.h"
#include "tier1/keyvalues.h"
#include <tier0/platform.h>
#include <tier0/memalloc.h>
#include <tier1/utlvector.h>

static bool s_bInviteSessionDelayedJoin = false;
static CreateInterfaceFn s_pfnDelegateFactory;
extern IMatchEventsSubscription* g_pMatchEventsSubscription;
extern IMatchSession* g_pMatchSession;
extern IMatchSystem* g_pMatchSystem;
extern IMatchTitle* g_pIMatchTitle;
extern IMatchTitleGameSettingsMgr* g_pIMatchTitleGameSettingsMgr;

#define DIAGNOSTIC_BUFFER_SIZE 0x1800
static char g_szDiagnosticInfoBuffer[DIAGNOSTIC_BUFFER_SIZE];

struct MmDiagInfoEntry_t
{
    uint32 m_unFrameCounter;
    uint32 m_msTimeReceived;
    uint32 m_unSize;
    char* m_pszInfo;
    MmDiagInfoEntry_t* m_pNext;
    uint32 m_Padding[3];
};

struct MmDiagInfo_t
{
    MmDiagInfoEntry_t* m_pHead = nullptr;
    MmDiagInfoEntry_t* m_pTail = nullptr;

    int m_numEntries = 0;
    uint32 m_unSizeTotal = 0;
};

int s_nDiagTrackRunFrame;
MmDiagInfo_t g_mmdiaginfo;

static void JoinInviteSession()
{
    if ( g_pMatchExtensions->GetIVEngineClient()->IsDrawingLoadingImage() )
        return;

    // if ( g_pMatchEventsSubscription && g_pMatchEventsSubscription->IsBroacasting() )
    //     return;

    // if ( !VerifyInviteEligibility() )
        // return;

    KeyValues *pSettings = KeyValues::FromString(
        "settings",
        " system { "
        " network LIVE "
        " } "
        " options { "
        " action joinsession "
        " } "
    );

    pSettings->SetUint64( "options/sessionid", 1/*s_InviteInfo*/ );

    KeyValues::AutoDelete autodelete( pSettings );

    // Q_memset( &s_InviteInfo, 0, sizeof( s_InviteInfo ) );

    g_pMatchFramework->MatchSession( pSettings );
}

namespace
{
    typedef void * (CMatchExtensions::* ExtFn_t)();

    struct MatchExtInterface_t
    {
        char const *m_szName;
        ExtFn_t m_pfnGetInterface;
        bool m_bConnected;
    };

    static MatchExtInterface_t s_table[] =
    {
        { LOCALIZE_INTERFACE_VERSION,		(ExtFn_t) &CMatchExtensions::GetILocalize,			false },
        { VENGINE_CLIENT_INTERFACE_VERSION,	(ExtFn_t) &CMatchExtensions::GetIVEngineClient,		false },
        { INTERFACEVERSION_VENGINESERVER,	(ExtFn_t) &CMatchExtensions::GetIVEngineServer,		false },
        { INTERFACEVERSION_GAMEEVENTSMANAGER2, (ExtFn_t) &CMatchExtensions::GetIGameEventManager2, false },
        { NULL, NULL, NULL }
    };
};

class CMatchFramework : public IMatchFramework
{
public:
    // Run frame of the matchmaking framework
    virtual void RunFrame();
    virtual void RunFrame_Invite();

    // Get matchmaking extensions
    virtual IMatchExtensions * GetMatchExtensions();

    // Get events container
    virtual IMatchEventsSubscription * GetEventsSubscription();

    // Get the matchmaking title interface
    virtual IMatchTitle * GetMatchTitle();

    // Get the match session interface of the current match framework type
    virtual IMatchSession * GetMatchSession();

    // Get the network msg encode/decode factory
    virtual IMatchNetworkMsgController * GetMatchNetworkMsgController();

    // Get the match system
    virtual IMatchSystem * GetMatchSystem();


    // Entry point to create session
    virtual void CreateSession( KeyValues *pSettings );

    // Entry point to match into a session
    virtual void MatchSession( KeyValues *pSettings );

    // Accept invite
    // TODO: Is this actually stubbed in the original code? - rogue
    virtual void AcceptInvite( int iController ) {}

    virtual bool ApplySettings(KeyValues* keyValues);

    // Close the session
    virtual void CloseSession();

    // Here's where the app systems get to learn about each other
    virtual bool Connect( CreateInterfaceFn factory );
    virtual void Disconnect()
    {
        // SteamApiContext_Shutdown();
        DisconnectTier2Libraries();
        ConVar_Unregister();
        DisconnectTier1Libraries();
    }

    // Here's where systems can access other interfaces implemented by this object
    // Returns NULL if it doesn't implement the requested interface
    virtual void *QueryInterface( const char *pInterfaceName );

    // Init, shutdown
    virtual InitReturnVal_t Init();
    virtual void Shutdown() {}

    virtual const AppSystemInfo_t* GetDependencies() { return NULL; }
    virtual AppSystemTier_t GetTier() { return APP_SYSTEM_TIER_OTHER; }

    virtual void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )
    {
        ReconnectInterface( factory, pInterfaceName );
    }

    virtual bool IsOnlineGame();

    void DiagnosticInfoAdd(const char* szReportLine);
    char* DiagnosticInfoGet();
    uint64 GetLastInviteFlags();
    IMatchTitleGameSettingsMgr* GetMatchTitleGameSettingsMgr();
    void OnEvent(KeyValues* pEvent);
    void SetCurrentMatchSession(IMatchSession *pNewMatchSession)
    {
        m_pMatchSession = pNewMatchSession;
        return;
    }

    void UpdateTeamProperties(KeyValues* pTeamProperties);
private:
    IMatchSession* m_pMatchSession = g_pMatchSession;
    bool m_bJoinTeamSession;
};

static void * InternalFactory( const char *pName, int *pReturnCode )
{
    if ( pReturnCode )
    {
        *pReturnCode = IFACE_OK;
    }

    if ( void *pInterface = s_pfnDelegateFactory ? s_pfnDelegateFactory( pName, pReturnCode ) : NULL )
    {
        return pInterface;
    }

    if ( void *pInterface = Sys_GetFactoryThis()( pName, pReturnCode ) )
    {
        return pInterface;
    }

    if ( pReturnCode )
    {
        *pReturnCode = IFACE_FAILED;
    }
    return NULL;
}

bool CMatchFramework::ApplySettings(KeyValues* keyValues)
{
    if (!g_pMatchExtensions->GetIServerGameDLL())
        return false;

    return g_pMatchExtensions->GetIServerGameDLL()->ApplyGameSettings(keyValues);
}

void CMatchFramework::RunFrame_Invite()
{
    if (s_bInviteSessionDelayedJoin)
    {
        JoinInviteSession();
        return;
    }
    return;
}

void CMatchFramework::CloseSession()
{
    IMatchSession* pMatchSession = m_pMatchSession;

    if (!pMatchSession)
        return;

    m_pMatchSession = nullptr;

    // pMatchSession->Close();

    KeyValues* pEvent = new KeyValues("OnMatchSessionUpdate", "state", "closed");

    g_pMatchEventsSubscription->BroadcastEvent(pEvent);
}

bool CMatchFramework::Connect(CreateInterfaceFn factory)
{
    CreateInterfaceFn ourFactory = InternalFactory;

    s_pfnDelegateFactory = factory;

    ConnectTier1Libraries(&ourFactory, 1);
    ConnectTier2Libraries(&ourFactory, 1);

    ConVar_Register(0, nullptr);

    for (int i = 0; s_table[i].m_szName != nullptr; ++i)
    {
        MatchExtInterface_t& entry = s_table[i];

        if (!entry.m_bConnected)
        {
            void* pvInterface = ourFactory(entry.m_szName, nullptr);

            if (pvInterface)
            {
                g_pMatchExtensions->RegisterExtensionInterface(entry.m_szName, pvInterface);
                entry.m_bConnected = true;
            }
        }
    }

    s_pfnDelegateFactory = nullptr;
    MathLib_Init(2.2f, 2.2f, 0.0f, 2, true, true, true, true);

    // SteamApiContext_Init();

    // if (g_pPlayerManager)
    // {
    //      g_pPlayerManager->OnGameUsersChanged();
    // }

    return true;
}

void CMatchFramework::CreateSession(KeyValues* pSettings)
{
    DevMsg("CreateSession: \n");
    // CKeyValuesDumpContextAsDevMsg ctx;
    // ctx.m_nDeveloperLevel = 1;

    // KeyValues::Dump(pSettings, reinterpret_cast<IKeyValuesDumpContext*>(&ctx), 0);

    const char* szNetwork = pSettings->GetString("system/network", "offline");

    // PlayerManager::RecomputePlayerXUIDs(g_pPlayerManager, szNetwork);

    // MatchSessionInternal* pMatchSessionNew = nullptr;
    // if (V_stricmp("offline", szNetwork) == 0)
    // {
    //     pMatchSessionNew = new CMatchSessionOfflineCustom(pSettings);
    // }
    //
    CloseSession();

    m_pMatchSession = g_pMatchSession; // because we only support offline currently
}

void CMatchFramework::DiagnosticInfoAdd(const char* szReportLine)
{
    MmDiagInfoEntry_t* pNew = static_cast<MmDiagInfoEntry_t*>(malloc(sizeof(MmDiagInfoEntry_t)));

    if (!pNew)
        return;

    memset(pNew, 0, sizeof(*pNew));

    pNew->m_unFrameCounter = s_nDiagTrackRunFrame;
    pNew->m_msTimeReceived = Plat_MSTime();
    pNew->m_unSize = szReportLine ? static_cast<uint32>(V_strlen(szReportLine)) : 0;

    if (szReportLine)
    {
        const size_t len = pNew->m_unSize + 1;

        pNew->m_pszInfo =
        static_cast<char*>(MemAlloc_Alloc(len));

        if (pNew->m_pszInfo)
            V_strcpy(pNew->m_pszInfo, szReportLine);
    }

    if (!g_mmdiaginfo.m_pTail)
    {
        g_mmdiaginfo.m_pHead = pNew;
        g_mmdiaginfo.m_pTail = pNew;
    }
    else
    {
        g_mmdiaginfo.m_pTail->m_pNext = pNew;
        g_mmdiaginfo.m_pTail = pNew;
    }

    ++g_mmdiaginfo.m_numEntries;
    g_mmdiaginfo.m_unSizeTotal += pNew->m_unSize;

    while (g_mmdiaginfo.m_pHead != g_mmdiaginfo.m_pTail && (g_mmdiaginfo.m_unSizeTotal >= 0x1801 || g_mmdiaginfo.m_numEntries >= 0x65))
    {
        MmDiagInfoEntry_t* pOld = g_mmdiaginfo.m_pHead;

        g_mmdiaginfo.m_pHead = pOld->m_pNext;

        if (pOld->m_pszInfo)
            free(pOld->m_pszInfo);

        --g_mmdiaginfo.m_numEntries;
        g_mmdiaginfo.m_unSizeTotal -= pOld->m_unSize;

        free(pOld);
    }
}

char* CMatchFramework::DiagnosticInfoGet()
{
    const uint32 msTimeNow = Plat_MSTime();
    g_szDiagnosticInfoBuffer[0] = '\0';
    CUtlBuffer buf(g_szDiagnosticInfoBuffer, sizeof(g_szDiagnosticInfoBuffer), CUtlBuffer::TEXT_BUFFER);

    for (MmDiagInfoEntry_t* p = g_mmdiaginfo.m_pHead; p != nullptr; p = p->m_pNext)
    {
        buf.Printf("F-%u@-%u\n%s\n", static_cast<uint32>(s_nDiagTrackRunFrame - p->m_unFrameCounter), static_cast<uint32>(msTimeNow - p->m_msTimeReceived), p->m_pszInfo ? p->m_pszInfo : "");
    }

    g_szDiagnosticInfoBuffer[DIAGNOSTIC_BUFFER_SIZE - 1] = '\0';
    return g_szDiagnosticInfoBuffer;
}

IMatchEventsSubscription* CMatchFramework::GetEventsSubscription()
{
    return g_pMatchEventsSubscription;
}

uint64 CMatchFramework::GetLastInviteFlags()
{
    return NULL;
}

IMatchExtensions* CMatchFramework::GetMatchExtensions()
{
    return g_pMatchExtensions;
}

IMatchSession* CMatchFramework::GetMatchSession()
{
    return m_pMatchSession;
}

IMatchSystem* CMatchFramework::GetMatchSystem()
{
    return g_pMatchSystem;
}

IMatchTitle* CMatchFramework::GetMatchTitle()
{
    return g_pIMatchTitle;
}

IMatchTitleGameSettingsMgr* CMatchFramework::GetMatchTitleGameSettingsMgr()
{
    return g_pIMatchTitleGameSettingsMgr;
}

InitReturnVal_t CMatchFramework::Init()
{
    return INIT_OK;
}

bool CMatchFramework::IsOnlineGame()
{
    return false;
}

void CMatchFramework::MatchSession(KeyValues* pSettings)
{
    // if (pSettings == nullptr)
    //     return;

    DevMsg("MatchSession was called\n");

    // CKeyValuesDumpContextAsDevMsg ctx;
    // ctx.m_nDeveloperLevel = 1;
    //
    // const char* szNetwork =
    // pSettings->GetString(pSettings, "system/network", "LIVE");
    //
    // const char* szAction = KeyValues::GetString(pSettings, "options/action", "");

    // PlayerManager::RecomputePlayerXUIDs(g_pPlayerManager, szNetwork);
    //
    // IMatchSessionInternal* pMatchSessionNew = nullptr;
    //
    // if (_V_stricmp(szAction, "joinsession") == 0)
    // {
    //     CMatchSessionOnlineClient* pSession =
    //     new CMatchSessionOnlineClient(pSettings);
    //
    //     pMatchSessionNew = &pSession->super_IMatchSessionInternal;
    // }
    // else if (_V_stricmp(szAction, "joininvitesession") == 0)
    // {
    //     return;
    // }
    // else
    // {
    //     CMatchSessionOnlineSearch* pSession =
    //     new CMatchSessionOnlineSearch(pSettings);
    //
    //     pMatchSessionNew = &pSession->super_IMatchSessionInternal;
    // }
    //
    // CloseSession();
    // m_pMatchSession = pMatchSessionNew;
}

void CMatchFramework::OnEvent(KeyValues* pEvent)
{
    if (!pEvent)
        return;

    const char* szEvent = pEvent->GetName();

    if (V_stricmp(szEvent, "mmF->CloseSession") == 0)
    {
        CloseSession();
        return;
    }

    if (V_stricmp(szEvent, "OnInvite") == 0)
    {
        const char* szAction = pEvent->GetString("action", "");

        if (V_stricmp(szAction, "join") == 0)
        {
            s_bInviteSessionDelayedJoin = true;
        }
        else if (V_stricmp(szAction, "deny") == 0)
        {
            // V_memset(&s_InviteInfo, 0, sizeof(s_InviteInfo));
            s_bInviteSessionDelayedJoin = false;
        }
    }
    else if (V_stricmp(szEvent, "OnSteamOverlayCall::LobbyJoin") == 0)
    {
        // GameLobbyJoinRequested_t msg{};
        // msg.m_steamIDLobby.m_steamid =
        // pEvent->GetUint64("sessionid", 0);
        // msg.m_steamIDFriend.m_steamid = 0xFFFFFFFFFFFFFFFFULL;
        // g_MatchSteamInviteListener.Steam_OnGameLobbyJoinRequested(&msg);
    }
    else if (V_stricmp(szEvent, "OnMatchSessionUpdate") == 0)
    {
        KeyValues* pUpdate = pEvent->FindKey("update");
        if (pUpdate)
        {
            const char* szAction =
            pUpdate->GetString("options/action", "");

            if (V_stricmp(szAction, "joinsession") == 0)
            {
                // HandleTeamSessionJoin(pUpdate);
            }
        }
    }

    // if (g_pPlayerManager)
    // g_pPlayerManager->OnEvent(pEvent);

    // if (g_pServerManager)
    // g_pServerManager->OnEvent(pEvent);

    // if (g_pDatacenter)
    //     g_pDatacenter->OnEvent(pEvent);
    //
    // if (g_pDlcManager)
    //     g_pDlcManager->OnEvent(pEvent);
    //
    // if (g_pIMatchTitleEventsSink)
    //     g_pIMatchTitleEventsSink->OnEvent(pEvent);

    if (m_pMatchSession)
        m_pMatchSession->OnEvent(pEvent);
}

void * CMatchFramework::QueryInterface( const char *pInterfaceName )
{
    if ( !Q_stricmp( pInterfaceName, IMATCHFRAMEWORK_VERSION_STRING ) )
        return static_cast< IMatchFramework* >( this );

    return NULL;
}

bool mm_events_listeners_validation = false;

void CMatchFramework::RunFrame()
{
    ++s_nDiagTrackRunFrame;

    if (mm_events_listeners_validation)
    {
        KeyValues* event = new KeyValues("mm_events_listeners_validation");

        if (g_pMatchEventsSubscription)
        {
            // g_pMatchEventsSubscription->OnEvent(event);
        }
        else
        {
            event->deleteThis();
        }
    }

    if (s_bInviteSessionDelayedJoin)
    {
        JoinInviteSession();
    }

    // g_MatchSteamInviteListener.RunFrame();
    if (m_pMatchSession)
    {
        m_pMatchSession->Update();
    }

    // if (g_pIMatchTitle)
    // {
    //     g_pIMatchTitle->Update();
    // }

    if (m_bJoinTeamSession)
    {
        m_bJoinTeamSession = false;
        // JoinTeamSession(m_pTeamSessionSettings);
        //
        // if (m_pTeamSessionSettings)
        // {
        //     m_pTeamSessionSettings->deleteThis();
        //     m_pTeamSessionSettings = nullptr;
        // }
    }
}

void CMatchFramework::UpdateTeamProperties(KeyValues* pTeamProperties)
{
    IMatchSession* pMatchSession = GetMatchSession();
    IMatchTitleGameSettingsMgr* pGameSettingsMgr =
    GetMatchTitleGameSettingsMgr();

    if (pMatchSession == nullptr || pGameSettingsMgr == nullptr)
    {
        return;
    }

    pMatchSession->UpdateTeamProperties(pTeamProperties);

    // int sessionId = pMatchSession->GetSessionID();

    // pGameSettingsMgr->UpdateTeamProperties(sessionId, pTeamProperties);
}

CMatchFramework g_MatchFramework;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CMatchFramework, IMatchFramework, IMATCHFRAMEWORK_VERSION_STRING, g_MatchFramework )
