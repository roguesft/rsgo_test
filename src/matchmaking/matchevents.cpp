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

#include "tier1/utlvector.h"
#include "tier1/keyvalues.h"
#include "tier1/strtools.h"
#include "matchmaking/imatchevents.h"

class CMatchEventsSubscription : public IMatchEventsSubscription
{
public:
    virtual CMatchEventsSubscription();
    virtual ~CMatchEventsSubscription();
    virtual void AddListener(IMatchEventsSink *pSink);
    virtual void RemoveListener(IMatchEventsSink *pSink);
    virtual void Subscribe( IMatchEventsSink *pSink );
    virtual void Unsubscribe( IMatchEventsSink *pSink );

    virtual void BroadcastEvent( KeyValues *pEvent );

    virtual void RegisterEventData( KeyValues *pEventData );
    virtual KeyValues * GetEventData( char const *szEventDataKey );
    virtual void Shutdown();
private:
    bool m_bBroadcasting;
    bool m_bAllowNestedBroadcasts;
    CUtlVector<IMatchEventsSink *> m_arrSinks;
    CUtlVector<KeyValues *> m_arrSentEvents;
    CUtlVector<KeyValues *> m_arrQueuedEvents;
    CUtlVector<int> m_arrIteratorsOutstanding;
    CUtlVector<KeyValues *> m_arrEventData;
    CUtlVector< int > m_arrRefCount;
};

CMatchEventsSubscription::CMatchEventsSubscription()
{
    m_bBroadcasting = false;
    m_bAllowNestedBroadcasts = false;
}

CMatchEventsSubscription::~CMatchEventsSubscription()
{
}

void CMatchEventsSubscription::AddListener(IMatchEventsSink *pSink)
{
    if (!pSink || m_arrSinks.HasElement(pSink))
        return;

    m_arrSinks.AddToTail(pSink);
}

void CMatchEventsSubscription::RemoveListener(IMatchEventsSink *pSink)
{
    int index = m_arrSinks.Find(pSink);

    if (index == m_arrSinks.InvalidIndex())
        return;

    m_arrSinks.Remove(index);

    for (int i = 0; i < m_arrIteratorsOutstanding.Count(); ++i)
    {
        if (index < m_arrIteratorsOutstanding[i])
            --m_arrIteratorsOutstanding[i];
    }
}

void CMatchEventsSubscription::BroadcastEvent(KeyValues *pEvent)
{
    if (!pEvent)
        return;

    if (!V_stricmp(pEvent->GetName(), "OnNetLanConnectionlessPacket"))
    {
        void *pRawPacket = pEvent->GetPtr("rawpkt", NULL);

        if (pRawPacket)
        {
            pEvent->deleteThis();

            return;
        }
    }

    if (m_bBroadcasting && !m_bAllowNestedBroadcasts)
    {
        m_arrQueuedEvents.AddToTail(pEvent);
        return;
    }

    m_bBroadcasting = true;
    m_arrSentEvents.InsertBefore(0, pEvent);
    m_arrIteratorsOutstanding.AddToTail(0);
    int iteratorIndex = m_arrIteratorsOutstanding.Count() - 1;

    while (m_arrIteratorsOutstanding[iteratorIndex] < m_arrSinks.Count())
    {
        int i = m_arrIteratorsOutstanding[iteratorIndex];
        IMatchEventsSink *pSink = m_arrSinks[i]; ++m_arrIteratorsOutstanding[iteratorIndex];

        if (pSink)
            pSink->OnEvent(pEvent);
    }

    m_arrIteratorsOutstanding.Remove(iteratorIndex);

    m_bBroadcasting = false;

    if (m_arrQueuedEvents.Count() > 0)
    {
        KeyValues *pQueued = m_arrQueuedEvents[0];

        m_arrQueuedEvents.Remove(0);

        pEvent->deleteThis();

        BroadcastEvent(pQueued);
        return;
    }

    for (int i = 0; i < m_arrEventData.Count(); ++i)
    {
        if (m_arrEventData[i])
            m_arrEventData[i]->deleteThis();
    }

    m_arrEventData.Purge();
    m_arrSentEvents.Purge();
    pEvent->deleteThis();
}

void CMatchEventsSubscription::RegisterEventData(KeyValues* pEventData)
{
    if (pEventData == nullptr)
        return;

    const char* szEventDataKey = pEventData->GetName();

    if (szEventDataKey == nullptr || szEventDataKey[0] == '\0')
        return;

    for (int k = 0; k < m_arrEventData.Count(); k++)
    {
        KeyValues* pRegistered = m_arrEventData[k];

        if (_V_stricmp(szEventDataKey, pRegistered->GetName()) == 0)
        {
            pRegistered->deleteThis();
            m_arrEventData[k] = pEventData;
            return;
        }
    }

    m_arrEventData.AddToTail(pEventData);
}

KeyValues* CMatchEventsSubscription::GetEventData(char const* szEventDataKey)
{
    FOR_EACH_VEC(m_arrEventData, i)
    {
        KeyValues* pRegistered = m_arrEventData[i];

        if (_V_stricmp(szEventDataKey, pRegistered->GetName()) == 0)
            return pRegistered;
    }

    FOR_EACH_VEC(m_arrSentEvents, i)
    {
        KeyValues* pRegistered = m_arrSentEvents[i];

        if (_V_stricmp(szEventDataKey, pRegistered->GetName()) == 0)
            return pRegistered;
    }

    return nullptr;
}

void CMatchEventsSubscription::Subscribe(IMatchEventsSink* pSink)
{
    if (pSink == nullptr)
        return;

    for (int i = 0; i < m_arrSinks.Count(); ++i)
    {
        if (m_arrSinks[i] == pSink)
        {
            ++m_arrRefCount[i];
            return;
        }
    }

    m_arrSinks.AddToTail(pSink);
    m_arrRefCount.InsertBefore(m_arrRefCount.Count(), 1);
}

void CMatchEventsSubscription::Unsubscribe(IMatchEventsSink* pSink)
{
    if (pSink == nullptr || m_arrSinks.Count() <= 0)
        return;

    int idx = m_arrSinks.Find(pSink);

    if (idx == m_arrSinks.InvalidIndex())
        return;

    if (--m_arrRefCount[idx] < 1)
    {
        m_arrSinks.Remove(idx);
        m_arrRefCount.Remove(idx);

        for (int k = 0; k < m_arrIteratorsOutstanding.Count(); ++k)
        {
            if (m_arrIteratorsOutstanding[k] >= idx)
                --m_arrIteratorsOutstanding[k];
        }
    }
}

void CMatchEventsSubscription::Shutdown()
{
    m_bBroadcasting = true;
    return;
}

CMatchEventsSubscription s_MatchEventsSubscribtion;
IMatchEventsSubscription* g_pMatchEventsSubscription = &s_MatchEventsSubscribtion;
