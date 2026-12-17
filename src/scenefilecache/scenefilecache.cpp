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

#include <assert.h>
#define Assert(x)
#include "scenefilecache/iscenefilecache.h"
#include "scenefilecache/sceneimagefile.h"
#include "interfaces/interfaces.h"
#include "tier1/lzmaDecoder.h"
#include "tier1/checksum_crc.h"
#include "tier0/platform.h"
#include "tier0/dbg.h"
#include "filesystem.h"
#include "tier1/utldict.h"
#include <stdint.h>
#define LittleLong( val ) ( val )

IFileSystem	*filesystem = NULL;

class CSceneFileCache : public ISceneFileCache
{
public:
    // async implemenation
    virtual size_t		GetSceneBufferSize( char const *filename );
    virtual bool		GetSceneData( char const *filename, byte *buf, size_t bufsize );

    // persisted scene data, returns true if valid, false otherwise
    virtual bool		GetSceneCachedData( char const *pFilename, SceneCachedData_t *pData );
    virtual short		GetSceneCachedSound( int iScene, int iSound );
    virtual const char	*GetSceneString( short stringId );
    virtual bool        GetSceneDataFromImage(char const* filename, int sceneID, byte* buffer, size_t* bufferSize);
    virtual int         FindSceneInImage(CSceneFileCache* param_1, char* filename);

    // Physically reloads image from disk
    virtual void		Reload();

    // Here's where the app systems get to learn about each other
    virtual bool Connect( CreateInterfaceFn factory );
    virtual void Disconnect() {}

    // Here's where systems can access other interfaces implemented by this object
    // Returns NULL if it doesn't implement the requested interface
    virtual void *QueryInterface( const char *pInterfaceName )  { return NULL; }

    // Init, shutdown
    virtual InitReturnVal_t Init();
    virtual void Shutdown();

    virtual const AppSystemInfo_t* GetDependencies() { return NULL; }
    virtual AppSystemTier_t GetTier() { return APP_SYSTEM_TIER_OTHER; }

    virtual void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )
    {
        ReconnectInterface( factory, pInterfaceName );
    }
private:
    CUtlBuffer m_SceneImageFile;
};

bool CSceneFileCache::Connect(CreateInterfaceFn factory)
{
    filesystem = (*factory)(FILESYSTEM_INTERFACE_VERSION, nullptr);
    return filesystem != nullptr;
}


InitReturnVal_t CSceneFileCache::Init()
{
    if (m_SceneImageFile.TellMaxPut() == 0)
    {
        CUtlBuffer* buffer = &m_SceneImageFile;

        bool loaded = filesystem->ReadFile("scenes/scenes.image", "GAME", buffer, 0, 0, 0);

        if (!loaded)
        {
            buffer->Purge();
        }
        else
        {
            int* header = reinterpret_cast<int*>(buffer->Base());
            if (header[0] != 0x46495356 || header[1] != 3)
            {
                Error("CSceneFileCache: Bad scene image file %s\n", "scenes/scenes.image");
                return INIT_OK;
            }
        }
    }

    return INIT_OK;
}

void CSceneFileCache::Shutdown()
{
    // CUtlBuffer& buffer = m_SceneImageFile;
    //
    // if (buffer.m_Memory.m_nGrowSize >= 0)
    // {
    //     if (buffer.m_Memory.m_pMemory != nullptr)
    //     {
    //         delete[] buffer.m_Memory.m_pMemory;
    //         buffer.m_Memory.m_pMemory = nullptr;
    //     }
    //
    //     buffer.m_Memory.m_nAllocationCount = 0;
    // }
}

// rogue - TODO
void /*__thiscall*/ CSceneFileCache::Reload()
{
    /* WARNING: Could not recover jumptable at 0x1000158d. Too many branches */
    /* WARNING: Treating indirect jump as call */
    // (**(code **)(this->_padding_ + 0x10))();
    // (**(code **)(this->_padding_ + 0xc))();
    Init();
    // return;
}

size_t CSceneFileCache::GetSceneBufferSize(char const* filename)
{
    char local_108[MAX_PATH];

    V_strncpy(local_108, filename, sizeof(local_108));
    V_FixSlashes(local_108, '\\');
    _V_strlower(local_108);

    int sceneID = FindSceneInImage(this, local_108);

    unsigned char* imageData = reinterpret_cast<unsigned char*>(m_SceneImageFile.Base());

    if (imageData == nullptr || sceneID < 0)
        return 0;

    int sceneCount = *reinterpret_cast<int*>(imageData + 8);

    if (sceneCount <= sceneID)
        return 0;

    int sceneEntryOffset = sceneID * 0x10 + *reinterpret_cast<int*>(imageData + 0x10);
    int sceneDataOffset = *reinterpret_cast<int*>(imageData + sceneEntryOffset + 4);
    unsigned char* sceneData = imageData + sceneDataOffset;

    CLZMA lzma;

    if (lzma.IsCompressed(sceneData))
    {
        return lzma.GetActualSize(sceneData);
    }

    return *reinterpret_cast<unsigned int*>(imageData + sceneEntryOffset + 8);
}

bool CSceneFileCache::GetSceneCachedData(char const* filename, SceneCachedData_t* pData)
{
    unsigned char* imageData = reinterpret_cast<unsigned char*>(m_SceneImageFile.Base());

    int sceneID = FindSceneInImage(this, filename);

    if (imageData == nullptr || sceneID < 0 || *reinterpret_cast<int*>(imageData + 8) <= sceneID)
    {
        pData->sceneId = -1;
        pData->msecs = 0;
        pData->m_fLastSpeakSecs = 0.0f;
        pData->numSounds = 0;
        return false;
    }

    int sceneTableOffset = *reinterpret_cast<int*>(imageData + 0x10);
    int sceneEntryOffset = sceneTableOffset + sceneID * 0x10;
    int sceneDataOffset = *reinterpret_cast<int*>(imageData + sceneEntryOffset + 0x0C);
    pData->sceneId = sceneID;
    pData->msecs = *reinterpret_cast<uint32_t*>(imageData + sceneDataOffset);
    int lastSpeakMilliseconds = *reinterpret_cast<int*>(imageData + sceneDataOffset + 4);
    pData->numSounds = *reinterpret_cast<int*>(imageData + sceneDataOffset + 8);
    pData->m_fLastSpeakSecs = static_cast<float>(lastSpeakMilliseconds) * 0.001f;

    return true;
}

short CSceneFileCache::GetSceneCachedSound(int iScene, int iSound)
{
    unsigned char* imageData = reinterpret_cast<unsigned char*>(m_SceneImageFile.Base());

    if (imageData == nullptr || iScene < 0)
        return -1;

    int sceneCount = *reinterpret_cast<int*>(imageData + 8);

    if (iScene >= sceneCount)
        return -1;

    int sceneTableOffset = *reinterpret_cast<int*>(imageData + 0x10);
    int sceneEntryOffset = sceneTableOffset + iScene * 0x10;
    int sceneDataOffset = *reinterpret_cast<int*>(imageData + sceneEntryOffset + 0x0C);
    int soundCount = *reinterpret_cast<int*>(imageData + sceneDataOffset + 8);

    if (iSound < 0 || iSound >= soundCount)
        return -1;

    return *reinterpret_cast<short*>(imageData + sceneDataOffset + 0x0C + iSound * 4);
}

const char* CSceneFileCache::GetSceneString(short stringID)
{
    unsigned char* imageData = reinterpret_cast<unsigned char*>(m_SceneImageFile.Base());

    if (imageData == nullptr || stringID < 0)
        return nullptr;

    int stringCount = *reinterpret_cast<int*>(imageData + 0x0C);

    if (stringID >= stringCount)
        return nullptr;

    int stringOffset = *reinterpret_cast<int*>(imageData + 0x14 + stringID * 4);

    return reinterpret_cast<char*>(imageData + stringOffset);
}

int CSceneFileCache::FindSceneInImage(CSceneFileCache* param_1, char* filename)
{
    unsigned char* imageData = reinterpret_cast<unsigned char*>(m_SceneImageFile.Base());

    if (imageData == nullptr)
        return -1;

    unsigned char* sceneTable = imageData + *reinterpret_cast<int*>(imageData + 0x10);
    char normalizedFilename[MAX_PATH];

    V_strncpy(normalizedFilename, filename, sizeof(normalizedFilename));
    _V_strlower(normalizedFilename);
    V_FixSlashes(normalizedFilename, '\\');

    CRC32_t filenameCRC;
    CRC32_Init(&filenameCRC);
    CRC32_ProcessBuffer(&filenameCRC, normalizedFilename, strlen(normalizedFilename));
    CRC32_Final(&filenameCRC);

    int sceneCount = *reinterpret_cast<int*>(imageData + 8);

    int left = 1;
    int right = sceneCount;

    while (left <= right)
    {
        int middle = (left + right) / 2;

        CRC32_t sceneCRC = *reinterpret_cast<uint32_t*>(sceneTable + (middle - 1) * 0x10);

        if (filenameCRC < sceneCRC)
        {
            right = middle - 1;
        }
        else if (filenameCRC > sceneCRC)
        {
            left = middle + 1;
        }
        else
        {
            return middle - 1;
        }
    }

    return -1;
}

bool CSceneFileCache::GetSceneDataFromImage(char const* filename, int sceneID, byte* buffer, size_t* bufferSize)
{
    byte* imageData = reinterpret_cast<unsigned char*>(m_SceneImageFile.Base());

    if (imageData == nullptr || sceneID < 0 || sceneID >= *reinterpret_cast<int*>(imageData + 8))
    {
        if (buffer != nullptr)
            buffer[0] = '\0';

        if (bufferSize != nullptr)
            *bufferSize = 0;

        return false;
    }

    int sceneTableOffset = *reinterpret_cast<int*>(imageData + 0x10);
    int sceneEntryOffset = sceneTableOffset + sceneID * 0x10;
    int sceneDataOffset = *reinterpret_cast<int*>(imageData + sceneEntryOffset + 4);
    byte* sceneData = imageData + sceneDataOffset;

    CLZMA lzma;

    if (lzma.IsCompressed(sceneData))
    {
        byte actualSize = lzma.GetActualSize(sceneData);

        if (buffer != nullptr)
        {
            uint32_t requestedSize = *bufferSize;

            if (requestedSize < actualSize)
            {
                byte* temporaryBuffer =
                static_cast<byte*>(MemAlloc_Alloc(actualSize));
                lzma.Uncompress(sceneData, temporaryBuffer);
                V_memcpy(buffer, temporaryBuffer, requestedSize);
                free(temporaryBuffer);
            }
            else
            {
                lzma.Uncompress(sceneData, buffer);
            }
        }

        if (bufferSize != nullptr)
            *bufferSize = actualSize;

        return true;
    }
    else
    {
        uint32_t actualSize = *reinterpret_cast<uint32_t*>(imageData + sceneEntryOffset + 8);

        if (buffer != nullptr)
        {
            uint32_t copySize = actualSize;

            if (*bufferSize < actualSize)
                copySize = *bufferSize;

            V_memcpy(buffer, sceneData, copySize);
        }

        if (bufferSize != nullptr)
            *bufferSize = actualSize;
    }

    return true;
}

bool CSceneFileCache::GetSceneData(char const* filename, byte* buf, size_t bufsize)
{
    char normalizedFilename[MAX_PATH];
    V_strncpy(normalizedFilename, filename, sizeof(normalizedFilename));
    V_FixSlashes(normalizedFilename, '\\');
    _V_strlower(normalizedFilename);

    int sceneID = FindSceneInImage(this, normalizedFilename);

    return GetSceneDataFromImage(filename, sceneID, buf, &bufsize);
}

static CSceneFileCache g_SceneFileCache;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CSceneFileCache, ISceneFileCache, SCENE_FILE_CACHE_INTERFACE_VERSION, g_SceneFileCache );

bool CLZMA::IsCompressed(unsigned char* pInput)
{
    lzma_header_t* pHeader = (lzma_header_t*)pInput;
    if (pHeader && pHeader->id == LZMA_ID)
    {
        return true;
    }

    return false;
}

unsigned int CLZMA::GetActualSize(unsigned char* pInput)
{
    lzma_header_t* pHeader = (lzma_header_t*)pInput;
    if (pHeader && pHeader->id == LZMA_ID)
    {
        return LittleLong(pHeader->actualSize);
    }

    return 0;
}

unsigned int CLZMA::Uncompress(unsigned char* pInput, unsigned char* pOutput)
{
    return 0;
}

#define CRC32_INIT_VALUE 0xFFFFFFFFUL
#define CRC32_XOR_VALUE  0xFFFFFFFFUL

#define NUM_BYTES 256
static const CRC32_t pulCRCTable[NUM_BYTES] =
{
    0x00000000, 0x77073096, 0xee0e612c, 0x990951ba,
    0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
    0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
    0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
    0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de,
    0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
    0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec,
    0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
    0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
    0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
    0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940,
    0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
    0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116,
    0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
    0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
    0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
    0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a,
    0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
    0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818,
    0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
    0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
    0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
    0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c,
    0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
    0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2,
    0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
    0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
    0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
    0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086,
    0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
    0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4,
    0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
    0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
    0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
    0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8,
    0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
    0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe,
    0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
    0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
    0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
    0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252,
    0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
    0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60,
    0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
    0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
    0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
    0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04,
    0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
    0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a,
    0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
    0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
    0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
    0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e,
    0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
    0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c,
    0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
    0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
    0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
    0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0,
    0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
    0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6,
    0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
    0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
    0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};

void CRC32_Init(CRC32_t* pulCRC)
{
    *pulCRC = CRC32_INIT_VALUE;
}

void CRC32_ProcessBuffer(CRC32_t* pulCRC, const void* pBuffer, int nBuffer)
{
    CRC32_t ulCrc = *pulCRC;
    unsigned char* pb = (unsigned char*)pBuffer;
    unsigned int nFront;
    int nMain;

    JustAfew:

    switch (nBuffer)
    {
        case 7:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);

        case 6:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);

        case 5:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);

        case 4:
            ulCrc ^= LittleLong(*(CRC32_t*)pb);
            ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
            ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
            ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
            ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
            *pulCRC = ulCrc;
            return;

        case 3:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);

        case 2:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);

        case 1:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);

        case 0:
            *pulCRC = ulCrc;
            return;
    }

    // We may need to do some alignment work up front, and at the end, so that
    // the main loop is aligned and only has to worry about 8 byte at a time.
    //
    // The low-order two bits of pb and nBuffer in total control the
    // upfront work.
    //
    nFront = ((uintp)pb) & 3;
    nBuffer -= nFront;
    switch (nFront)
    {
        case 3:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);
        case 2:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);
        case 1:
            ulCrc = pulCRCTable[*pb++ ^ (unsigned char)ulCrc] ^ (ulCrc >> 8);
    }

    nMain = nBuffer >> 3;
    while (nMain--)
    {
        ulCrc ^= LittleLong(*(CRC32_t*)pb);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc ^= LittleLong(*(CRC32_t*)(pb + 4));
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
        pb += 8;
    }

    nBuffer &= 7;
    goto JustAfew;
}

void CRC32_Final(CRC32_t* pulCRC)
{
    *pulCRC ^= CRC32_XOR_VALUE;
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

#endif
