#include "cbase.h"
#include "../eventlog.h"

CEventLog g_EventLog;

#ifndef SWARM_DLL
IGameSystem* GameLogSystem()
{
	return &g_EventLog;
}
#else
CEventLog* GameLogSystem()
{
	return &g_EventLog;
}
#endif