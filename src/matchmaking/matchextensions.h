#ifndef MATCHEXTENSIONS_H
#define MATCHEXTENSIONS_H

#pragma once

#include "tier1/utlvector.h"
#include "tier1/keyvalues.h"
#include "tier1/strtools.h"
#include "matchmaking/imatchextensions.h"
#include "interfaces/interfaces.h"
#include "eiface.h"
#include "gameui/igameui.h"
#include "cdll_int.h"
#include "igameevents.h"
#include "tier1/UtlStringMap.h"

struct RegisteredInterface_t
{
    void* m_pvInterface;
    int m_nRefCount;

    RegisteredInterface_t()
    : m_pvInterface(nullptr),
    m_nRefCount(0)
    {
    }
};

class CMatchExtensions : public CTier2AppSystem<IMatchExtensions>
{
public:
    // Registers an extension interface
    virtual void RegisterExtensionInterface( char const *szInterfaceString, void *pvInterface );

    // Unregisters an extension interface
    virtual void UnregisterExtensionInterface( char const *szInterfaceString, void *pvInterface );

    // Gets a pointer to a registered extension interface
    virtual void * GetRegisteredExtensionInterface( char const *szInterfaceString );

    void OnExtensionInterfaceUpdated(const char* szInterfaceString, void* pvInterface);

    vgui::ILocalize * GetILocalize() { return m_exts.m_pILocalize; }
    IVEngineClient * GetIVEngineClient() { return m_exts.m_pIVEngineClient; }
    IVEngineServer * GetIVEngineServer() { return m_exts.m_pIVEngineServer; }
    IServerGameDLL * GetIServerGameDLL() { return m_exts.m_pIServerGameDLL; }
    IGameEventManager2 * GetIGameEventManager2() { return m_exts.m_pIGameEventManager2; }
    IBaseClientDLL * GetIBaseClientDLL() { return m_exts.m_pIBaseClientDLL; }
    IGameUI*         GetIGameUI() { return m_exts.m_pIGameUI; }

    typedef CUtlStringMap< RegisteredInterface_t > InterfaceMap_t;
    InterfaceMap_t m_mapRegisteredInterfaces;
protected:
    struct Exts_t
    {
        inline Exts_t() { memset( this, 0, sizeof( *this ) ); }

        vgui::ILocalize *m_pILocalize;
        IVEngineClient *m_pIVEngineClient;
        IVEngineServer *m_pIVEngineServer;
        IServerGameDLL *m_pIServerGameDLL;
        IGameEventManager2 *m_pIGameEventManager2;
        IBaseClientDLL *m_pIBaseClientDLL;
        IGameUI        *m_pIGameUI;
    }
    m_exts;
private:
    CUtlSymbolTable m_SymbolTable;
    CUtlVector<RegisteredInterface_t> m_RegisteredInterfaces;
};

extern CMatchExtensions *g_pMatchExtensions;
#endif
