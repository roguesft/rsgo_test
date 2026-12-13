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
#include "matchmaking/imatchsystem.h"
extern IDatacenter* g_pDatacenter;
extern IMatchVoice* g_pMatchVoice;
extern IServerManager* g_pServerManager;
extern IPlayerManager* g_pPlayerManager;
#include "matchmaking/imatchtitle.h"

ConVar mm_matchmaking_version( "mm_matchmaking_version", "9" );

void MM_Title_RichPresence_Update( KeyValues *pFullSettings, KeyValues *pUpdatedSettings ) {}

class CMatchTitle : public IMatchTitle, public IMatchEventsSink,
public IGameEventListener2
{
public:
    virtual InitReturnVal_t Init();
    virtual void Shutdown();
public:
    // Title ID
    virtual uint64 GetTitleID() { return NULL; }

    // Service ID for XLSP
    virtual uint64 GetTitleServiceID() { return NULL; }

    // Whether we are a single-player title or multi-player title
    virtual bool IsMultiplayer() { return false; }

    // Prepare network startup params for the title
    virtual void PrepareNetStartupParams( void *pNetStartupParams ) {}

    // Get total number of players supported by the title
    virtual int GetTotalNumPlayersSupported() { return 64; } // FIXME: Can we make this a greater numerical digit or must we match with CS:GO? - rogue

    // Get a guest player name
    virtual char const * GetGuestPlayerName( int iUserIndex );

    // Decipher title data fields
    virtual TitleDataFieldsDescription_t const * DescribeTitleDataStorage() {} // TODO

    // Title achievements
    virtual TitleAchievementsDescription_t const * DescribeTitleAchievements();

    // Title avatar awards
    virtual TitleAvatarAwardsDescription_t const * DescribeTitleAvatarAwards();

    // Title leaderboards
    virtual KeyValues * DescribeTitleLeaderboard( char const *szLeaderboardView ) { return NULL; } // TODO

    // Sets up all necessary client-side convars and user info before
    // connecting to server
    virtual void PrepareClientForConnect( KeyValues *pSettings ) {} // TODO

    // Start up a listen server with the given settings
    virtual bool StartServerMap( KeyValues *pSettings );
public:
    virtual void OnEvent( KeyValues *pEvent );
public:
    virtual void FireGameEvent( IGameEvent *event );
    virtual int	 GetEventDebugID( void ) { return 0x2a; }

public:
    CMatchTitle();
    ~CMatchTitle();
};

char const* CMatchTitle::GetGuestPlayerName( int iUserIndex )
{
    if ( vgui::ILocalize *pLocalize = g_pMatchExtensions->GetILocalize() )
    {
        if ( wchar_t* wStringTableEntry = pLocalize->Find( "#SFUI_LocalPlayer" ) )
        {
            static char szName[ MAX_PLAYER_NAME_LENGTH ] = {0};
            pLocalize->ConvertUnicodeToANSI( wStringTableEntry, szName, ARRAYSIZE( szName ) );
            return szName;
        }
    }

    return "";
}

TitleAchievementsDescription_t const * CMatchTitle::DescribeTitleAchievements()
{
    static TitleAchievementsDescription_t tad[] =
    {
        { NULL, NULL }
    };

    return tad;
}

TitleAvatarAwardsDescription_t const * CMatchTitle::DescribeTitleAvatarAwards()
{
    static TitleAvatarAwardsDescription_t taad[] =
    {
        { NULL, NULL }
    };

    return taad;
}

bool CMatchTitle::StartServerMap( KeyValues *pSettings )
{
    int numPlayers = 1;

    char const *szMap = pSettings->GetString( "game/map", NULL );
    if ( !szMap )
        return false;

    if ( !g_pMatchExtensions->GetIVEngineServer() )
        return false;
    if ( !g_pMatchExtensions->GetIVEngineServer()->IsMapValid( szMap ) )
        return false;

    KeyValues *pGameDllReserve = g_pMatchFramework->GetMatchNetworkMsgController()->PackageGameDetailsForReservation( pSettings );
    KeyValues::AutoDelete autodelete( pGameDllReserve );

    pGameDllReserve->SetString( "map/mapcommand", ( numPlayers <= 1 ) ? "map" : "ss_map" );

    if ( !Q_stricmp( "commentary", pSettings->GetString( "options/play", "" ) ) )
        pGameDllReserve->SetString( "map/mapcommand", "map_commentary" );

    g_pMatchExtensions->GetIVEngineClient()->StartLoadingScreenForKeyValues( pGameDllReserve );

    return true;
}

void CMatchTitle::OnEvent( KeyValues *pEvent )
{
    const char *e = pEvent->GetName();

    if ( !Q_stricmp( e, "OnPlayerRemoved" ) || !Q_stricmp( e, "OnPlayerUpdated" ) )
        MM_Title_RichPresence_Update( GetCurrentMatchSessionSettings(), NULL );

    else if ( !Q_stricmp( e, "OnPlayerMachinesConnected" ) || !Q_stricmp( e, "OnPlayerMachinesDisconnected" ) )
    {
        IMatchSession *s = g_pMatchFramework->GetMatchSession();
        if ( !s ) return;

        KeyValues *p = new KeyValues( "Update" );
        UpdateAggregateMembersSettings( s->GetSessionSettings(), p->FindKey( "update", true ) );
        s->UpdateSessionSettings( KeyValues::AutoDeleteInline( p ) );
    }

    else if ( !Q_stricmp( e, "OnMatchSessionUpdate" ) )
    {
        const char *state = pEvent->GetString( "state" );

        if ( !Q_stricmp( state, "updated" ) )
        {
            if ( KeyValues *u = pEvent->FindKey( "update" ) )
                MM_Title_RichPresence_Update( GetCurrentMatchSessionSettings(), u );
        }
        else if ( !Q_stricmp( state, "created" ) || !Q_stricmp( state, "ready" ) )
        {
            MM_Title_RichPresence_Update( GetCurrentMatchSessionSettings(), NULL );

            if ( IMatchSession *s = g_pMatchFramework->GetMatchSession() )
                g_bPlayingTrainingMap = !Q_stricmp( "training", s->GetSessionSettings()->GetString( "game/type" ) );
        }
        else if ( !Q_stricmp( state, "closed" ) )
        {
            if ( g_bPlayingTrainingMap )
            {
                g_bPlayingTrainingMap = false;
                g_pMatchExtensions->GetIVEngineClient()->ClientCmd_Unrestricted(CFmtStr( "host_writeconfig_ss %d", XBX_GetPrimaryUserId() ) );
            }
            MM_Title_RichPresence_Update( NULL, NULL );
        }
    }
    else if ( !Q_stricmp( e, "Client::CmdKeyValues" ) )
    {
        if ( KeyValues *c = pEvent->GetFirstTrueSubKey() )
            if ( !Q_stricmp( c->GetName(), "ExtendedServerInfo" ) )
            {
                KeyValuesDumpAsDevMsg( c, 2, 1 );
                g_pGameTypes->SetAndParseExtendedServerInfo( c );
            }
    }
    else if ( !Q_stricmp( e, "OnEngineClientSignonStateChange" ) )
    {
        int old = pEvent->GetInt( "old", 0 ), now = pEvent->GetInt( "new", 0 );
        if ( ( old >= SIGNONSTATE_CONNECTED && now < SIGNONSTATE_CONNECTED ) || ( old < SIGNONSTATE_FULL && now >= SIGNONSTATE_FULL ) )
            MM_Title_RichPresence_Update( NULL, NULL );
    }
    else if ( !Q_stricmp( e, "OnEngineDisconnectReason" ) || !Q_stricmp( e, "OnEngineEndGame" ) )
        MM_Title_RichPresence_Update( NULL, NULL );
}

void CMatchTitle::FireGameEvent( IGameEvent *pIGameEvent )
{
    char const *szGameEvent = pIGameEvent->GetName();
    if ( !szGameEvent || !*szGameEvent )
        return;

    if ( !Q_stricmp( "round_start", szGameEvent ) ||
        !Q_stricmp( "round_end", szGameEvent ) ||
        !Q_stricmp( "game_newmap", szGameEvent ) ||
        !Q_stricmp( "player_connect", szGameEvent ) ||
        !Q_stricmp( "player_disconnect", szGameEvent ) )
    {
        MM_Title_RichPresence_Update( NULL, NULL );
    }

    IMatchSession *pMatchSession = g_pMatchFramework->GetMatchSession();
    if ( !pMatchSession )
        return;
    KeyValues *pSessionSettings = pMatchSession->GetSessionSettings();
    char const *szGameServer = pSessionSettings->GetString( "server/server", "" );
    char const *szSystemLock = pSessionSettings->GetString( "system/lock", "" );
    if ( ( !szGameServer || !*szGameServer ) &&
        ( !szSystemLock || !*szSystemLock ) )
        return;

    char const *szSessionType = pMatchSession->GetSessionSystemData()->GetString( "type", NULL );
    if ( szSessionType && !Q_stricmp( szSessionType, "client" ) )
        return;

    if ( !Q_stricmp( "round_start", szGameEvent ) )
    {
        KeyValues *kvUpdate = KeyValues::FromString(
            "update",
            " update { "
            " game { "
            " state game "
            " } "
            " } "
        );
        KeyValues::AutoDelete autodelete( kvUpdate );

        pMatchSession->UpdateSessionSettings( kvUpdate );
    }
    else if ( !Q_stricmp( "round_end", szGameEvent ) )
    {
        g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( new KeyValues(
            "OnProfilesWriteOpportunity", "reason", "checkpoint"
        ) );
    }
    else if ( !Q_stricmp( "finale_start", szGameEvent ) )
    {
        pMatchSession->UpdateSessionSettings( KeyValues::AutoDeleteInline( KeyValues::FromString(
            "update",
            " update { "
            " game { "
            " state finale "
            " } "
            " } "
        ) ) );
    }
    else if ( !Q_stricmp( "game_newmap", szGameEvent ) )
    {
        const char *szMapName = pIGameEvent->GetString( "mapname", "" );

        KeyValues *kvUpdate = KeyValues::FromString(
            "update",
            " update { "
            " game { "
            " state game "
            " } "
            " } "
        );
        KeyValues::AutoDelete autodelete( kvUpdate );

        Assert( szMapName && *szMapName );
        if ( szMapName && *szMapName )
        {
            kvUpdate->SetString( "update/game/map", szMapName );

            char const *szWorkshopMap = g_pMatchExtensions->GetIVEngineClient()->GetLevelNameShort();
            if ( StringHasPrefix( szWorkshopMap, "workshop" ) )
            {
                size_t nLenMapName = Q_strlen( szMapName );
                size_t nShortMapName = Q_strlen( szWorkshopMap );
                if ( ( nShortMapName >= nLenMapName ) &&
                    !Q_stricmp( szWorkshopMap + nShortMapName - nLenMapName, szMapName ) )
                    kvUpdate->SetString( "update/game/map", szWorkshopMap );
            }
        }

        pMatchSession->UpdateSessionSettings( kvUpdate );

        g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( new KeyValues(
            "OnProfilesWriteOpportunity", "reason", "checkpoint"
        ) );
    }
    else if ( !Q_stricmp( "server_pre_shutdown", szGameEvent ) )
    {
        char const *szReason = pIGameEvent->GetString( "reason", "quit" );
        if ( !Q_stricmp( szReason, "quit" ) )
        {
            DevMsg( "Received server_pre_shutdown notification - server is shutting down...\n" );

            g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( new KeyValues(
                "OnEngineDisconnectReason", "reason", "Server shutting down"
            ) );
        }
    }
}

class CMatchTitleGameSettingsMgr : public IMatchTitleGameSettingsMgr
{
public:
    // Extends server game details
    virtual void ExtendServerDetails( KeyValues *pDetails, KeyValues *pRequest );

    // Adds the essential part of game details to be broadcast
    virtual void ExtendLobbyDetailsTemplate( KeyValues *pDetails, char const *szReason, KeyValues *pFullSettings );

    // Extends game settings update packet for lobby transition,
    // either due to a migration or due to an endgame condition
    virtual void ExtendGameSettingsForLobbyTransition( KeyValues *pSettings, KeyValues *pSettingsUpdate, bool bEndGame );


    // Rolls up game details for matches grouping
    //	valid pDetails, null pRollup
    //		returns a rollup representation of pDetails to be used as an indexing key
    //	valid pDetails, valid pRollup (usually called second time)
    //		rolls the details into the rollup, aggregates some values, when
    //		the aggregate values are missing in pRollup, then this is the first
    //		details entry being aggregated and would establish the first rollup
    //		returns pRollup
    //	null pDetails, valid pRollup
    //		tries to determine if the rollup should remain even though no details
    //		matched it, adjusts pRollup to represent no aggregated data
    //		returns null to drop pRollup, returns pRollup to keep rollup
    virtual KeyValues * RollupGameDetails( KeyValues *pDetails, KeyValues *pRollup, KeyValues *pQuery );


    // Defines session search keys for matchmaking
    virtual KeyValues * DefineSessionSearchKeys( KeyValues *pSettings );

    // Defines dedicated server search key
    virtual KeyValues * DefineDedicatedSearchKeys( KeyValues *pSettings ) { return NULL; }


    // Initializes full game settings from potentially abbreviated game settings
    virtual void InitializeGameSettings( KeyValues *pSettings );

    // Extends game settings update packet before it gets merged with
    // session settings and networked to remote clients
    virtual void ExtendGameSettingsUpdateKeys( KeyValues *pSettings, KeyValues *pUpdateDeleteKeys );

    // Prepares system for session creation
    virtual KeyValues * PrepareForSessionCreate( KeyValues *pSettings );


    // Executes the command on the session settings, this function on host
    // is allowed to modify Members/Game subkeys and has to fill in modified players KeyValues
    // When running on a remote client "ppPlayersUpdated" is NULL and players cannot
    // be modified
    virtual void ExecuteCommand( KeyValues *pCommand, KeyValues *pSessionSystemData, KeyValues *pSettings, KeyValues **ppPlayersUpdated );

    // Prepares the host lobby for game or adjust settings of new players who
    // join a game in progress, this function is allowed to modify
    // Members/Game subkeys and has to fill in modified players KeyValues
    virtual void PrepareLobbyForGame( KeyValues *pSettings, KeyValues **ppPlayersUpdated );

    // Prepares the host team lobby for game adjusting the game settings
    // this function is allowed to prepare modification package to update
    // Game subkeys.
    // Returns the update/delete package to be applied to session settings
    // and pushed to dependent two sesssion of the two teams.
    virtual KeyValues * PrepareTeamLinkForGame( KeyValues *pSettingsLocal, KeyValues *pSettingsRemote ) {} // TODO
};

CMatchTitleGameSettingsMgr g_MatchTitleGameSettingsMgr;
IMatchTitleGameSettingsMgr *g_pIMatchTitleGameSettingsMgr = &g_MatchTitleGameSettingsMgr;

void CMatchTitleGameSettingsMgr::ExtendServerDetails( KeyValues *pDetails, KeyValues *pRequest )
{
    char const *szMapName = NULL;

    if ( !szMapName )
        szMapName = "";

    pDetails->SetString( "game/state", "game" );
    pDetails->SetString( "game/mode", "coop" );
    pDetails->SetString( "game/map", szMapName );
}

void CMatchTitleGameSettingsMgr::ExtendLobbyDetailsTemplate( KeyValues *pDetails, char const *szReason, KeyValues *pFullSettings )
{
	static KeyValues *pkvExt = KeyValues::FromString(
		"settings",
		" game { "
			" map #empty# "
			" mode #empty# "
			" state #empty# "
			" mp_coop_start #empty# "
			" } "
		" } "
		);

	pDetails->MergeFrom( pkvExt, KeyValues::MERGE_KV_UPDATE );

	if ( szReason && !Q_stricmp( szReason, "reserve" ) )
	{
		if ( char const *szSaveGame = pFullSettings->GetString( "game/save", NULL ) )
		{
			pDetails->SetString( "game/save", szSaveGame );
		}
    }
}

void CMatchTitleGameSettingsMgr::ExtendGameSettingsForLobbyTransition( KeyValues *pSettings, KeyValues *pSettingsUpdate, bool bEndGame )
{
    pSettingsUpdate->SetString( "game/state", "lobby" );
}

KeyValues *CMatchTitleGameSettingsMgr::RollupGameDetails(KeyValues *pDetails,KeyValues *pRollup,KeyValues *pQuery)
{
    if(!pDetails&&!pRollup)return NULL;
    if(!pDetails)
    {
        if(pRollup->GetInt("game/missioninfo/builtin",0))return NULL;
        char const *szWebsite=pRollup->GetString("game/missioninfo/website",NULL);
        if(!szWebsite||!*szWebsite)return NULL;
        int const nInstalledVersion=1;
        if(pRollup->GetInt("game/missioninfo/version",0)<=nInstalledVersion)return NULL;
        if(KeyValues *pAgg=pRollup->FindKey("rollup")){pRollup->RemoveSubKey(pAgg);pAgg->deleteThis();}
        return pRollup;
    }
    if(!pRollup)
    {
        char const *szGameMode=pDetails->GetString("game/mode");
        if(!szGameMode||!*szGameMode)return NULL;
        char const *szCampaign=pDetails->GetString("game/map");
        if(!szCampaign||!*szCampaign)return NULL;
        pRollup=new KeyValues("rollup");
        CRC32_t uRollupKey=0;
        CRC32_Init(&uRollupKey);
        pRollup->SetString("game/mode",szGameMode);
        AppendToRollup(szGameMode,uRollupKey);
        pRollup->SetString("game/map",szCampaign);
        AppendToRollup(szCampaign,uRollupKey);
        if(char const *szGameState=pQuery->GetString("game/state",NULL))
        {
            char const *szState=pDetails->GetString("game/state",NULL);
            if(szState&&*szState)pRollup->SetString("game/state",szState);
        }
        pRollup->SetUint64("rollupkey",uRollupKey);
        return pRollup;
    }
    if(pDetails&&pRollup)
    {
        int iVersion=pRollup->GetInt("game/missioninfo/version",-1),iVersionD=pDetails->GetInt("game/missioninfo/version");
        if(iVersionD>iVersion)pRollup->FindKey("game/missioninfo",true)->MergeFrom(pDetails->FindKey("game/missioninfo"),KeyValues::MERGE_KV_UPDATE);
        char const *szGameState=pDetails->GetString("game/state","game");
        if(Q_stricmp(szGameState,"lobby")&&Q_stricmp(szGameState,"game"))szGameState="game";
        CFmtStr strRollupKey("rollup/%s",szGameState);
        pRollup->SetInt(strRollupKey,1+pRollup->GetInt(strRollupKey));
        return pRollup;
    }
    return NULL;
}

KeyValues *CMatchTitleGameSettingsMgr::DefineSessionSearchKeys(KeyValues *pSettings)
{
    KeyValues *pResult = new KeyValues("SessionSearch");
    pResult->SetInt("numPlayers", pSettings->GetInt("members/numPlayers", 1));

    if (char const *v = pSettings->GetString("game/state", NULL))
        pResult->SetString("Filter=/game:state", v);

    if (char const *v = pSettings->GetString("game/mode", NULL))
        pResult->SetString("Filter=/game:mode", v);

    if (KeyValues *kv = pSettings->FindKey("game/mp_coop_start"))
        pResult->SetInt("Near/game:mp_coop_start", kv->GetInt());

    if (char const *v = pSettings->GetString("game/platform", NULL))
        pResult->SetString("Filter=/game:platform", v);

    DefineSessionSearchKeys_BuiltIn(pSettings, pResult);
    return pResult;
}

void CMatchTitleGameSettingsMgr::InitializeGameSettings( KeyValues *pSettings, char const *szReason )
{
    if ( !Q_stricmp( pSettings->GetString( "system/netflag" ), "teamlink" ) )
        return;

    InitializeMemberSettings( pSettings );

    if ( !Q_stricmp( szReason, "client" ) )
        return;

    UpdateAggregateMembersSettings( pSettings, pSettings );

    if ( StringHasPrefix( szReason, "search" ) )
        return;

    KeyValues *kv = pSettings->FindKey( "game", true );
    kv->SetString( "state", "lobby" );
    KeyValuesAddDefaultString( kv, "mode", "coop" );
    KeyValuesAddDefaultString( kv, "map", "default" );
    pSettings->SetInt( "members/numSlots", Q_stricmp( pSettings->GetString( "game/mode", "coop" ), "sp" ) ? 2 : 1 );
}

void CMatchTitleGameSettingsMgr::ExtendGameSettingsUpdateKeys( KeyValues *pSettings, KeyValues *pUpdateDeleteKeys )
{
    if ( pUpdateDeleteKeys->FindKey( "delete/game/map" ) )
    {
        pUpdateDeleteKeys->SetString( "delete/game/missioninfo", "delete" );
    }
}

KeyValues * CMatchTitleGameSettingsMgr::PrepareForSessionCreate( KeyValues *pSettings )
{
    DevMsg( "PrepareForSessionCreate: matchmaking version %d\n", mm_matchmaking_version.GetInt(); );
    return NULL;
}

void CMatchTitleGameSettingsMgr::ExecuteCommand( KeyValues *pCommand, KeyValues *pSessionSystemData, KeyValues *pSettings, KeyValues **ppPlayersUpdated )
{
    char const *szCommand = pCommand->GetName();

    if ( !Q_stricmp( "Game::PlayerInfo", szCommand ) )
    {
        if ( !Q_stricmp( "host", pSessionSystemData->GetString( "type", "host" ) ) &&
            ppPlayersUpdated )
        {
            // TODO: IMplement me!
            // OnRunCommand_PlayerInfo( pCommand, pSettings, ppPlayersUpdated );
            return;
        }
    }
}

void CMatchTitleGameSettingsMgr::PrepareLobbyForGame( KeyValues *pSettings, KeyValues **ppPlayersUpdated )
{
    IMatchSession *pSession = g_pMatchFramework->GetMatchSession();
    if ( !pSession )
        return;
    KeyValues *kvUpdate = new KeyValues( "update" );
    KeyValues::AutoDelete autodelete_kvUpdate( kvUpdate );
    kvUpdate->SetString( "update/system/netflag", "noleave" );
    char const *szMap = pSettings->GetString( "game/map" );
    char const *szGameMode = pSettings->GetString( "game/mode" );
    pSession->UpdateSessionSettings( kvUpdate );
}
