#include "asw_system.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

#include <time.h>


bool ASW_System_GetCurrentTimeAndDate(int *year, int *month, int *dayOfWeek, int *day, int *hour, int *minute, int *second)
{
	struct tm timeinfo;
	Plat_GetLocalTime( &timeinfo );

	if (year)
	{
		*year = timeinfo.tm_year;
	}
	if (month)
	{
		*month = timeinfo.tm_mon;
	}
	if (dayOfWeek)
	{
		*dayOfWeek = timeinfo.tm_wday;
	}
	if (day)
	{
		*day = timeinfo.tm_mday;
	}
	if (hour)
	{
		*hour = timeinfo.tm_hour;
	}
	if (minute)
	{
		*minute = timeinfo.tm_min;
	}
	if (second)
	{
		*second = timeinfo.tm_sec;
	}
	return true;
}


const char *Sys_FindFirst (FileFindHandle_t &searchhandle, const char *path, char *basename, int namelength )
{
	if (searchhandle != FILESYSTEM_INVALID_FIND_HANDLE)
	{
		Msg("Sys_FindFirst without close");
		g_pFullFileSystem->FindClose(searchhandle);		
	}

	const char* psz = g_pFullFileSystem->FindFirst(path, &searchhandle);
	if (basename && psz)
	{
		Q_FileBase(psz, basename, namelength );
	}

	return psz;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *basename - 
// Output : char *Sys_FindNext
//-----------------------------------------------------------------------------
const char* Sys_FindNext (FileFindHandle_t &searchhandle, char *basename, int namelength)
{
	const char *psz = g_pFullFileSystem->FindNext(searchhandle);
	if ( basename && psz )
	{
		Q_FileBase(psz, basename, namelength );
	}

	return psz;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : void Sys_FindClose
//-----------------------------------------------------------------------------

void Sys_FindClose (FileFindHandle_t &searchhandle)
{
	if ( FILESYSTEM_INVALID_FIND_HANDLE != searchhandle )
	{
		g_pFullFileSystem->FindClose(searchhandle);
		searchhandle = FILESYSTEM_INVALID_FIND_HANDLE;
	}
}

#if __GNUC__ > 5

extern "C" float __powf_finite(float x, float y)
{
	return powf(x, y);
}

extern "C" double __atan2_finite(double y, double x)
{
	return atan2(y, x);
}

extern "C" float __logf_finite(float f)
{
	return logf(f);
}

extern "C" float __acosf_finite(float f)
{
	return acosf(f);
}

extern "C" double __exp_finite(double f)
{
	return exp(f);
}

extern "C" float __expf_finite(float f)
{
	return expf(f);
}

extern "C" double __pow_finite(double x, double y)
{
	return pow(x, y);
}

extern "C" double __log_finite(double f)
{
	return log(f);
}

extern "C" double __log10_finite(double x) {
	return std::log10(x);
}

extern "C" float __atan2f_finite(float y, float x) {
	return std::atan2f(y, x);
}

extern "C" float __acos_finite(float num) {
	return acosf(num);
}

extern "C" float __asin_finite( float num ) {
	return asinf(num);
}

// from Emulsion SDK
#include <keyvalues.h>
void KeyValues::SetNextKey( KeyValues *pDat )
{
	m_pPeer = pDat;
}

KeyValues *KeyValues::GetFirstSubKey()
{
	return m_pSub;
}

KeyValues *KeyValues::GetNextKey()
{
	return m_pPeer;
}

#endif
