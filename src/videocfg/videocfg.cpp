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
 *
 */

/* This is totally reverse-engineered code and may be wrong */

#include "KeyValues.h"
#include <filesystem.h>
#include "tier0/platform.h"
#include "mathlib/IceKey.h"
#include "videocfg.h"

struct VideoConfigSetting_t
{
    const char *m_pSettingVar;
    bool		m_bChooseLower;
    bool		m_bSaved;
    bool		m_bConVar;
    bool		m_bUseAutoOption;
};

struct SystemLevelConvar_t
{
    const char *m_pConVar;
    bool m_bChooseLower;
    bool m_bAllowed;
};

SystemLevelConvar_t s_pConVarsAllowedInSystemLevel[] =
{
    { "lower_body",						true, true },
    { "r_shadow_half_update_rate",		false, true },
    { "r_rainparticledensity",			true, true },
    { "cl_particle_fallback_base",		false, true },
    { "cl_particle_fallback_multiplier",false, true },
    { "r_flashlightdepthtexture",		true, true },
    { "r_shadowrendertotexture",		true, true },
    { "r_shadowfromworldlights",		true, true },
    { "cl_detaildist",					true, true },
    { "cl_detailfade",					true, true },
    { "r_drawmodeldecals",				true, false },
    { "r_decalstaticprops",				true, false },
    { "ragdoll_sleepaftertime",			true, true },
    { "cl_phys_maxticks",				true, true },
    { "r_worldlightmin",				true, true },
    { "props_break_max_pieces",			true, true },
    { "r_worldlights",					true, true },
    { "r_decals",						true, false },
    { "r_decal_overlap_count",			true, false },
    { "mat_bumpmap",					true, true },
    { "mat_detail_tex",					true, true },
    { "mat_specular",					true, true },
    { "mat_phong",						true, true },
    { "mat_grain_enable",				true, true },
    { "mat_local_contrast_enable",		true, true },
    { "mat_motion_blur_enabled",		true, true },
    { "mat_disablehwmorph",				false, true },
    { "r_overlayfademin",				true, true },
    { "r_overlayfademax",				true, true },
    { "z_mob_simple_shadows",			false, true },
    { "cl_ragdoll_maxcount",			true, true },
    { "cl_ragdoll_maxcount_gib",		true, true },
    { "cl_ragdoll_maxcount_generic",	true, true },
    { "cl_ragdoll_maxcount_special",	true, true },
    { "sv_ragdoll_maxcount",			true, true },
    { "sv_ragdoll_maxcount_gib",		true, true },
    { "sv_ragdoll_maxcount_generic",	true, true },
    { "sv_ragdoll_maxcount_special",	true, true },
    { "z_infected_decals",				true, true },
    { "cl_impacteffects_limit_general",	true, true },
    { "cl_impacteffects_limit_exit",	true, true },
    { "cl_impacteffects_limit_water",	true, true },
    { "cl_ragdoll_self_collision",		true, true },
    { "cl_player_max_decal_count",		true, true },
    { "cl_footstep_fx",					true, true },
    { "mp_usehwmvcds",					true, true },
    { "mp_usehwmmodels",				true, true },
    { "mat_depthfeather_enable",		true, true },
    { "mat_dxlevel",					true, true },
    { "r_flashlightinfectedfov",		true, true },
    { "r_flashlightinfectedfar",		true, true },
    { "r_flashlightinfectedlinear",		true, true },
    { "r_rootlod",						false, true },
    { "mat_picmip",						false, true },
    { "mat_force_vertexfog",			false, true },
    { "r_simpleworldmodel_waterreflections_fullscreen",		 false, true },
    { "r_simpleworldmodel_drawforrecursionlevel_fullscreen", true, true },
    { "r_simpleworldmodel_drawbeyonddistance_fullscreen",	 true, true },
    { "r_simpleworldmodel_waterreflections_splitscreen",	 true, true },
    { "r_simpleworldmodel_drawforrecursionlevel_splitscreen",true, true },
    { "r_simpleworldmodel_drawbeyonddistance_splitscreen",	 true, true },
    { "r_simpleworldmodel_waterreflections_pip",			 true, true },
    { "r_simpleworldmodel_drawforrecursionlevel_pip",		 true, true },
    { "r_simpleworldmodel_drawbeyonddistance_pip",			 true, true },
    { "r_lod_switch_scale",									 true, true },
    { "r_lod",												 false, true },
};

static VideoConfigSetting_t s_pVideoConfigSettingsWhitelist[] =
{
    { "setting.cpu_level",										true,		true,		true,	true },
    { "setting.gpu_level",										true,		true,		true,	true },
    { "setting.mat_antialias",									true,		true,		true,	true },
    { "setting.mat_aaquality",									true,		true,		true,	true },
    { "setting.mat_forceaniso",									true,		true,		true,	true },
    { "setting.mat_vsync",										true,		true,		true },
    { "setting.mat_triplebuffered",								true,		true,		true },
    { "setting.mat_grain_scale_override",						true,		true,		true },
    { "setting.gpu_mem_level",									true,		true,		true,	true },
    { "setting.mem_level",										true,		true,		true },
    { "setting.videoconfig_version",							true,		true,		true },
    { "setting.mat_queue_mode",									true,		true,		true },
    { "setting.mat_tonemapping_occlusion_use_stencil",			false,		false,		true },
    { "setting.csm_quality_level",								true,		true,		true,	true },
    { "setting.mat_software_aa_strength",						true,		true,		true },
    { "setting.mat_motion_blur_enabled",						true,		true,		true },
    { "setting.fullscreen",										true,		true,		false },
    { "setting.nowindowborder",									true,		true,		false },
    { "setting.aspectratiomode",								true,		true,		false },
    { "setting.defaultres",										true,		true,		false },
    { "setting.defaultresheight",								true,		true,		false },
    { "setting.dxlevel",										true,		false,		false },
    { "setting.mindxlevel",										true,		false,		false },
    { "setting.maxdxlevel",										true,		false,		false },
    { "setting.preferhardwaresync",								true,		false,		false },
    { "setting.centroidhack",									true,		false,		false },
    { "setting.preferzprepass",									true,		false,		false },
    { "setting.prefertexturesinhwmemory",						true,		false,		false },
    { "setting.laptop",											true,		false,		false },
    { "setting.suppresspixelshadercentroidhackfixup",			true,		false,		false },
    { "setting.nouserclipplanes",								true,		false,		false },
    { "setting.unsupported",									true,		false,		false },
};

void WriteVideoCfgDataToFile(const char* fileName, CUtlBuffer* buffer)
{
    if (!fileName || !buffer || !g_pFullFileSystem)
        return;

    g_pFullFileSystem->CreateDirHierarchy("USRLOCAL", "USRLOCAL");
    g_pFullFileSystem->WriteFile(fileName, "USRLOCAL", *buffer);
}

bool VerifyVideoConfigSettingRequired(const char* setting)
{
    if (!setting)
        return false;

    return true;
}

void AddNewKeysUsingVideoWhitelist(KeyValues* modKeys, KeyValues* configKeys)
{
    if (!modKeys || !configKeys)
        return;

    for (KeyValues* subKey = modKeys->GetFirstSubKey(); subKey; subKey = subKey->GetNextKey())
    {
        const char* settingName = subKey->GetName();

        for (VideoConfigSetting_t* setting = s_pVideoConfigSettingsWhitelist; setting->m_pSettingVar; ++setting)
        {

            if (_V_stricmp(setting->m_pSettingVar, settingName) != 0)
                continue;

            if (!configKeys->FindKey(settingName))
                configKeys->SetString(settingName, subKey->GetString());

            break;
        }
    }
}

void CopySettingKeysUsingVideoWhitelist( KeyValues *pModKeys, KeyValues *pConfigKeys )
{
    for( KeyValues *pSubKey = pModKeys->GetFirstSubKey(); pSubKey; pSubKey = pSubKey->GetNextKey() )
    {
        const char *pSubKeyName = pSubKey->GetName();

        int iVar;
        bool bWhiteListedVar = false;
        int nVideoConfigCount = ARRAYSIZE( s_pVideoConfigSettingsWhitelist );
        for ( iVar = 0; iVar < nVideoConfigCount; ++iVar )
        {
            if ( !V_stricmp( s_pVideoConfigSettingsWhitelist[iVar].m_pSettingVar, pSubKeyName ) )
            {
                bWhiteListedVar = true;
                break;
            }
        }

        if ( !bWhiteListedVar )
            continue;

        if ( pConfigKeys->FindKey( pSubKeyName ) )
        {
            float flOldValue = pConfigKeys->GetFloat( pSubKeyName );
            float flNewValue = pSubKey->GetFloat();
            if ( s_pVideoConfigSettingsWhitelist[iVar].m_bChooseLower )
            {
                if ( flNewValue >= flOldValue )
                    continue;
            }
            else
            {
                if ( flNewValue <= flOldValue )
                    continue;
            }
        }

        const char *pValue = pSubKey->GetString();
        pConfigKeys->SetString( pSubKeyName, pValue );
    }
}

void AddCPULevelKeys(KeyValues* modKeys, KeyValues* videoConfigKeys)
{
    if (!modKeys || !videoConfigKeys)
        return;

    const int processorCount = 1;

    for (KeyValues* modKey = modKeys->GetFirstSubKey(); modKey; modKey = modKey->GetNextKey())
    {
        KeyValues* minKey = modKey->FindKey("min");
        KeyValues* maxKey = modKey->FindKey("max");

        if (!minKey || !maxKey)
            continue;

        const int minProcessors = minKey->GetInt();
        const int maxProcessors = maxKey->GetInt();

        if (processorCount < minProcessors || processorCount > maxProcessors)
            continue;

        CopySettingKeysUsingVideoWhitelist(modKey, videoConfigKeys);
    }
}

void AddMemoryKeys(KeyValues* modKeys, int32_t memory, KeyValues* videoConfigKeys)
{
    if (!modKeys || !videoConfigKeys)
        return;

    for (KeyValues* modKey = modKeys->GetFirstSubKey(); modKey; modKey = modKey->GetNextKey())
    {
        KeyValues* minKey = modKey->FindKey("min");
        KeyValues* maxKey = modKey->FindKey("max");

        if (!minKey || !maxKey)
            continue;

        const int minMemory = minKey->GetInt();
        const int maxMemory = maxKey->GetInt();

        if (memory < minMemory || memory > maxMemory)
            continue;

        CopySettingKeysUsingVideoWhitelist(modKey, videoConfigKeys);
    }
}

void AddVideoMemoryKeys( KeyValues *pModKeys, int nVidMemory, KeyValues *pVideoConfigKeys )
{
    for( KeyValues *pModKey = pModKeys->GetFirstSubKey(); pModKey; pModKey = pModKey->GetNextKey() )
    {
        KeyValues *pMinMegaTexels = pModKey->FindKey( "min megatexels" );
        KeyValues *pMaxMegaTexels = pModKey->FindKey( "max megatexels" );
        if ( pMinMegaTexels && pMaxMegaTexels )
        {
            int nMin = pMinMegaTexels->GetInt();
            int nMax = pMaxMegaTexels->GetInt();

            if ( nMin <= nVidMemory && nVidMemory <= nMax )
            {
                CopySettingKeysUsingVideoWhitelist( pModKey, pVideoConfigKeys );
            }
        }
    }
}

bool AddVideoCardKeys(KeyValues* modKeys, int32_t vendorID, int32_t deviceID, KeyValues* videoConfigKeys)
{
    if (!modKeys || !videoConfigKeys)
        return false;

    bool foundDevice = false;

    for (KeyValues* modKey = modKeys->GetFirstSubKey(); modKey; modKey = modKey->GetNextKey())
    {
        const char* vendorString = modKey->GetString("vendorid", nullptr);

        if (!vendorString)
            continue;

        char* end = nullptr;
        const long currentVendor = strtol(vendorString, &end, 16);

        if (end == vendorString || currentVendor == -1)
            continue;

        const char* minDeviceString = modKey->GetString("mindeviceid", nullptr);
        const char* maxDeviceString = modKey->GetString("maxdeviceid", nullptr);

        if (!minDeviceString || !maxDeviceString)
            continue;

        const long minDevice = strtol(minDeviceString, &end, 16);

        if (end == minDeviceString || minDevice == -1)
            continue;

        const long maxDevice = strtol(maxDeviceString, &end, 16);

        if (end == maxDeviceString || maxDevice == -1)
            continue;

        if (static_cast<int>(currentVendor) != vendorID)
            continue;

        if (deviceID < minDevice || deviceID > maxDevice)
            continue;

        if (!modKey->FindKey("unknown")) {
            CopySettingKeysUsingVideoWhitelist(modKey, videoConfigKeys);
            foundDevice = true;
        } else {
            AddNewKeysUsingVideoWhitelist(modKey, videoConfigKeys);
        }
    }

    return foundDevice;
}

void AddDXLevelKeys(KeyValues* modKeys, int32_t dxLevel, KeyValues* videoConfigKeys)
{
    if (!modKeys || !videoConfigKeys)
        return;

    for (KeyValues* modKey = modKeys->GetFirstSubKey(); modKey; modKey = modKey->GetNextKey())
    {
        KeyValues* dxKey = modKey->FindKey("dxlevel");

        if (!dxKey || dxKey->GetInt() != dxLevel)
            continue;

        AddNewKeysUsingVideoWhitelist(modKey, videoConfigKeys);
    }
}

bool ParseConfigKeys(VidMatConfigData_t* configData)
{
    if (!configData || !g_pFullFileSystem || !configData->pConfigKeys)
        return false;

    if (!g_pFullFileSystem->FileExists(configData->szFileName, configData->szPathID))
        return false;

    KeyValues* fileKeys = new KeyValues("FileKeys");

    if (!fileKeys)
        return false;

    const bool loaded = fileKeys->LoadFromFile(g_pFullFileSystem, configData->szFileName, configData->szPathID);

    if (loaded) {
        AddCPULevelKeys(fileKeys, configData->pConfigKeys);
        AddMemoryKeys(fileKeys, configData->nSystemMemory, configData->pConfigKeys);
        AddVideoMemoryKeys(fileKeys, configData->nVideoMemory, configData->pConfigKeys);

        const bool foundDevice = AddVideoCardKeys(fileKeys, configData->nVendorID, configData->nDeviceID, configData->pConfigKeys);

        if (!foundDevice)
            AddDXLevelKeys(fileKeys, configData->nDXLevel, configData->pConfigKeys);
    }

    fileKeys->deleteThis();
    return loaded;
}

const unsigned char* GetModEncryptionKey(const char* modName)
{
    if (!modName)
        return nullptr;

    if (V_strnicmp("left4dead", modName, 8) == 0)
        return reinterpret_cast<const unsigned char*>("zp14Hi(]");

    if (V_strnicmp("portal2", modName, 6) == 0)
        return reinterpret_cast<const unsigned char*>("UrE66!Ap");

    if (V_strnicmp("csgo", modName, 4) == 0)
        return reinterpret_cast<const unsigned char*>("aY7!rn[z");

    if (V_strnicmp("infested", modName, 8) == 0)
        return reinterpret_cast<const unsigned char*>("sW9.JupP");

    if (V_strnicmp("ep2", modName, 3) == 0)
        return reinterpret_cast<const unsigned char*>("Xx81uBl)");

    if (V_strnicmp("tf", modName, 2) == 0 ||
        V_strnicmp("nimbus", modName, 6) == 0)
        return reinterpret_cast<const unsigned char*>("E2NcUkG2");

    if (V_strnicmp("dota", modName, 4) == 0)
        return reinterpret_cast<const unsigned char*>("dAIt1IL!");

    return reinterpret_cast<const unsigned char*>("X8bU2qll");
}

KeyValues* ReadEncryptedKVFile(char* relativePath, char* pathID, char* modName)
{
    // TODO
    return (KeyValues*)true;
}

void PerformSystemConfiguration(KeyValues* result, int32_t systemLevel, char* configFile, char* modName, bool useSplitScreenCfg, bool vguiIsSplitScreen)
{
    if (!result || !configFile || !modName)
        return;

    char configPath[260];

    if (systemLevel == 0x169)
        V_snprintf(configPath, sizeof(configPath), "cfg\\%s_ps3", configFile);
    else
        V_snprintf(configPath, sizeof(configPath), "cfg\\%s_%d", configFile, systemLevel);

    V_strncat(configPath, "_pc", sizeof(configPath), -1);

    if (useSplitScreenCfg && vguiIsSplitScreen)
        V_strncat(configPath, "_ss", sizeof(configPath), -1);

    V_strncat(configPath, ".ekv", sizeof(configPath), -1);

    KeyValues* configKeys = ReadEncryptedKVFile(configPath, "GAME", modName);

    if (!configKeys) {
        DevWarning("PerformSystemConfiguration: Missing %s\n", configPath);
        return;
    }

    for (KeyValues* key = configKeys->GetFirstSubKey(); key; key = key->GetNextKey())
    {
        const char* conVarName = key->GetName();
        bool allowed = false;

        for (int i = 0; i < 0x46; ++i)
        {
            const SystemLevelConvar_t& conVar = s_pConVarsAllowedInSystemLevel[i];

            if (_V_stricmp(conVar.m_pConVar, conVarName) != 0)
                continue;

            if (!conVar.m_bAllowed)
                break;

            KeyValues* existingKey = result->FindKey(conVarName);

            if (existingKey) {
                const float oldValue = existingKey->GetFloat();
                const float newValue = key->GetFloat();

                if (conVar.m_bChooseLower) {
                    if (oldValue <= newValue)
                        break;
                } else {
                    if (newValue <= oldValue)
                        break;
                }
            }

            result->SetString(conVarName, key->GetString());
            allowed = true;
            break;
        }

        if (!allowed) {
            bool knownConVar = false;

            for (int i = 0; i < 0x46; ++i)
            {
                if (V_stricmp(s_pConVarsAllowedInSystemLevel[i].m_pConVar, conVarName) == 0) {
                    knownConVar = true;
                    break;
                }
            }

            if (!knownConVar) {
                DevWarning("PerformSystemConfiguration: Bad convar found in %s - %s\n",configFile, conVarName);
            }
        }
    }

    configKeys->deleteThis();
}


void UpdateSystemLevel(int32_t cpuLevel, int32_t gpuLevel, int32_t memoryLevel, int32_t gpuMemoryLevel, bool vguiIsSplitScreen, char* modName)
{
    if (!modName)
        return;

    KeyValues* configKeys = new KeyValues("kv");

    if (!configKeys)
        return;

    PerformSystemConfiguration(configKeys, cpuLevel, "cpu_level", modName, true, vguiIsSplitScreen);
    PerformSystemConfiguration(configKeys, gpuLevel, "gpu_level", modName, false, vguiIsSplitScreen);
    PerformSystemConfiguration(configKeys, memoryLevel, "mem_level", modName, false, vguiIsSplitScreen);
    PerformSystemConfiguration(configKeys, gpuMemoryLevel, "gpu_mem_level", modName, false, vguiIsSplitScreen);

    for (KeyValues* key = configKeys->GetFirstSubKey(); key; key = key->GetNextKey())
    {
        const char* conVarName = key->GetName();

        ConVar* conVar = g_pCVar->FindVar(conVarName);

        if (!conVar)
            continue;

        bool commandLineOverride = false;

        for (int i = 1; i < CommandLine()->ParmCount(); ++i) {
            const char* parameter = CommandLine()->GetParm(i);

            if (!parameter || parameter[0] != '+')
                continue;

            if (_V_stricmp(conVarName, parameter + 1) == 0) {
                commandLineOverride = true;
                break;
            }
        }

        if (commandLineOverride)
        {
            Warning("UpdateSystemLevel: System configuration ignoring %s due to command line override\n", conVarName);
            continue;
        }

        const int flags = conVar->GetFlags();

        if ((flags & (FCVAR_ARCHIVE | FCVAR_CHEAT | FCVAR_REPLICATED)) != 0)
        {
            Warning("UpdateSystemLevel: ConVar %s controlled by gpu_level/cpu_level must not be marked as FCVAR_ARCHIVE or FCVAR_CHEAT!\n", conVarName);
            continue;
        }

        conVar->SetValue(key->GetString());
    }

    configKeys->deleteThis();
}


bool CopyDefaultVideoToCurrentVideoConfig(char* defaultFileName, char* currentFileName) {
    if (!defaultFileName || !currentFileName || !g_pFullFileSystem)
        return false;

    if (!g_pFullFileSystem->FileExists(defaultFileName, "USRLOCAL"))
        return false;

    KeyValues* defaultKeys = new KeyValues("DefaultKeys");

    if (!defaultKeys)
        return false;

    const bool loaded = defaultKeys->LoadFromFile(g_pFullFileSystem, defaultFileName, "USRLOCAL");

    if (!loaded) {
        defaultKeys->deleteThis();
        return false;
    }

    CUtlBuffer buffer(0, 0, true);

    WriteVideoCfgDataToFile(currentFileName, &buffer);

    defaultKeys->deleteThis();

    return true;
}


bool ResetVideoConfigToDefaults(KeyValues* configKeys) {
    const bool copied = CopyDefaultVideoToCurrentVideoConfig("cfg/videodefaults.txt", "cfg/video.txt");

    if (!copied || !configKeys)
        return copied;

    return configKeys->LoadFromFile(g_pFullFileSystem, "cfg/video.txt", "USRLOCAL");
}

bool BLoadUserVideoConfigFileFromDisk(KeyValues *pConfigKeys)
{
    if (!pConfigKeys->LoadFromFile(g_pFullFileSystem, "cfg/video.txt", "USRLOCAL"))
    {
        return false;
    }

    KeyValues *kvDefaultSettings = new KeyValues("default");

    if (!kvDefaultSettings->LoadFromFile(g_pFullFileSystem, "cfg/videodefaults.txt", "USRLOCAL"))
    {
        kvDefaultSettings->deleteThis();
        kvDefaultSettings = nullptr;
    }

    for (KeyValues *kvSubKey = pConfigKeys->GetFirstSubKey(); kvSubKey; kvSubKey = kvSubKey->GetNextKey())
    {
        const char *szSetting = StringAfterPrefix(kvSubKey->GetName(), "setauto.");

        if (szSetting)
        {
            char chNewAutoName[128];

            V_snprintf(chNewAutoName, "setting.%s", szSetting);

            KeyValues *kvValueDefault = kvDefaultSettings ? kvDefaultSettings->FindKey(chNewAutoName) : nullptr;

            if (kvValueDefault)
            {
                KeyValues *kvCopy = kvValueDefault->MakeCopy();
                pConfigKeys->AddSubKey(kvCopy);
            }
        }
    }

    if (kvDefaultSettings)
        kvDefaultSettings->deleteThis();

    return true;
}

bool ReadCurrentVideoConfig(KeyValues *pConfigKeys, bool bDefault)
{
    if (pConfigKeys == nullptr)
        return false;

    if (bDefault)
    {
        if (!g_pFullFileSystem->FileExists("cfg/videodefaults.txt", "USRLOCAL"))
        {
            return false;
        }

        return pConfigKeys->LoadFromFile(g_pFullFileSystem, "cfg/videodefaults.txt", "USRLOCAL");
    }
    else
    {
        if (!g_pFullFileSystem->FileExists("cfg/video.txt", "USRLOCAL"))
        {
            return false;
        }

        return BLoadUserVideoConfigFileFromDisk(pConfigKeys);
    }
}

bool UpdateCurrentVideoConfig(int32_t nWidth, int32_t nHeight, int32_t nAspectRatioMode, bool bFullscreen, bool bNoWindow, bool bUseRestartConvars)
{
    return true;
}
