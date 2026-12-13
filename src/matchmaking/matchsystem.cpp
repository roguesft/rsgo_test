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

class CMatchSystem : public IMatchSystem
{
public:
    virtual IPlayerManager * GetPlayerManager()
    {
        return g_pPlayerManager;
    }
    virtual IMatchVoice * GetMatchVoice()
    {
        return g_pMatchVoice;
    }
    virtual IServerManager * GetUserGroupsServerManager()
    {
        return g_pServerManager;
    }
    virtual ISearchManager * CreateGameSearchManager( KeyValues *pParams )
    {
        CSearchManager s_SearchMgrImpl;
        ISearchManager s_SearchMgr = &s_SearchMgrImpl;
        return s_SearchMgr;
    }
    virtual IDatacenter * GetDatacenter()
    {
        return g_pDatacenter;
    }
};

