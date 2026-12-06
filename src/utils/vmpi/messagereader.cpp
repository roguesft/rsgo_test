#include <messbuf.h>
#include <cstdlib>
#include <cstring>
#include "vmpi_distribute_work.h"
#include <filesystem.h>

bool g_bUseMPI = false;
bool g_bMPIMaster = false;

int
MessageBuffer::read(void * p, int bytes)
{
    if (offset + bytes > len) return -1;
    memcpy(p, data + offset, bytes);

    offset += bytes;
    return offset;
}

int
MessageBuffer::write(void const * p, int bytes)
{
    if (bytes + len > size) {
        resize(bytes + len);
    }
    memcpy(data + len, p, bytes);
    int res = len;
    len += bytes;

    return res;
}

void
MessageBuffer::resize(int minsize)
{
    if (minsize < size) return;

    if (size * 2 > minsize) minsize = size * 2;

    char * odata = data;
    data = (char *) malloc(minsize);
    memcpy(data, odata, len);
    size = minsize;
    free(odata);
}

void VMPI_SetCurrentStage( char const* ) {}

double DistributeWork(
    uint64 nWorkUnits,				// how many work units to dole out
    ProcessWorkUnitFn processFn,	// workers implement this to process a work unit and send results back
    ReceiveWorkUnitFn receiveFn		// the master implements this to receive a work unit
)
{
}

/*
void RunMPIBuildVisLeafs(void){}
void CmdLib_FPrintf( FileHandle_t hFile, const char *pFormat, ... ) {} // win32 func, STUB!
char* CmdLib_FGets( char *pOut, int outSize, FileHandle_t hFile ) { return pOut; } // win32 func, STUB!
void CmdLib_Cleanup() {}
void CmdLib_Exit(int exitCode) {
    exit(exitCode);
}
void InstallAllocationFunctions() {} // stubbed in csgo already
void InstallSpewFunction() {}
void VMPI_ExceptionFilter( unsigned long, void* ) {}
void VRAD_SetupMPI( int argc, char **argv ) {}*/
