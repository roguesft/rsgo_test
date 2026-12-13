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

#include "matchextensions.h"

void* CMatchExtensions::GetRegisteredExtensionInterface(const char* szInterfaceString)
{
    if (!szInterfaceString)
        return nullptr;

    RegisteredInterface_t* pInfo = m_mapRegisteredInterfaces.Find(szInterfaceString);

    if (!pInfo || pInfo->m_nRefCount < 1)
        return nullptr;

    return pInfo->m_pvInterface;
}

void CMatchExtensions::OnExtensionInterfaceUpdated(const char* szInterfaceString, void* pvInterface)
{
    typedef void * Exts_t::* Ext_t;

    struct CachedInterfacePtr_t
    {
        char const *m_szName;
        Ext_t m_ppInterface;
    };

    static CachedInterfacePtr_t s_table[] =
    {
        { LOCALIZE_INTERFACE_VERSION,		(Ext_t) &Exts_t::m_pILocalize },
        { VENGINE_CLIENT_INTERFACE_VERSION,	(Ext_t) &Exts_t::m_pIVEngineClient },
        { INTERFACEVERSION_VENGINESERVER,	(Ext_t) &Exts_t::m_pIVEngineServer },
        { INTERFACEVERSION_SERVERGAMEDLL,	(Ext_t) &Exts_t::m_pIServerGameDLL },
        { INTERFACEVERSION_GAMEEVENTSMANAGER2, (Ext_t) &Exts_t::m_pIGameEventManager2 },
        { CLIENT_DLL_INTERFACE_VERSION,		( Ext_t ) &Exts_t::m_pIBaseClientDLL },
        { nullptr, nullptr } // required to terminate list
    };

    if (!szInterfaceString)
        return;

    for (int i = 0; s_table[i].m_szName != nullptr; ++i)
    {
        if (V_stricmp(s_table[i].m_szName, szInterfaceString) == 0)
        {
            reinterpret_cast<Exts_t*>(&m_exts)->*s_table[i].m_ppInterface = pvInterface;
        }
    }
}

void CMatchExtensions::RegisterExtensionInterface(const char* szInterfaceString, void* pvInterface)
{
    if (!szInterfaceString || !pvInterface)
        return;

    RegisteredInterface_t& rInfo = m_mapRegisteredInterfaces[szInterfaceString];

    if (rInfo.m_nRefCount == 0)
        rInfo.m_pvInterface = pvInterface;

    ++rInfo.m_nRefCount;

    OnExtensionInterfaceUpdated(szInterfaceString, pvInterface);
}

void CMatchExtensions::UnregisterExtensionInterface(const char* szInterfaceString, void* pvInterface)
{
    if (!szInterfaceString || !pvInterface)
        return;

    RegisteredInterface_t& rInfo = m_mapRegisteredInterfaces[szInterfaceString];

    if (rInfo.m_nRefCount > 0)
    {
        --rInfo.m_nRefCount;

        if (rInfo.m_nRefCount == 0)
        {
            rInfo.m_pvInterface = nullptr;

            OnExtensionInterfaceUpdated(szInterfaceString, nullptr);
        }
    }
}

CMatchExtensions g_MatchExtensionsImpl;
CMatchExtensions *g_pMatchExtensions = &g_MatchExtensionsImpl;
