#include "cbase.h"
#include "../eventlog.h"

CEventLog g_EventLog;

CEventLog* GameLogSystem()
{
	return &g_EventLog;
}
