#ifndef VRAD
#include "cbase.h"
#else
#define LittleLong( val ) ( val )
#endif
#include "tier1/lzmaDecoder.h"

//-----------------------------------------------------------------------------
// Returns true if buffer is compressed.
//-----------------------------------------------------------------------------
bool CLZMA::IsCompressed(unsigned char* pInput)
{
	lzma_header_t* pHeader = (lzma_header_t*)pInput;
	if (pHeader && pHeader->id == LZMA_ID)
	{
		return true;
	}

	// unrecognized
	return false;
}


//-----------------------------------------------------------------------------
// Returns uncompressed size of compressed input buffer. Used for allocating output
// buffer for decompression. Returns 0 if input buffer is not compressed.
//-----------------------------------------------------------------------------
unsigned int CLZMA::GetActualSize(unsigned char* pInput)
{
	lzma_header_t* pHeader = (lzma_header_t*)pInput;
	if (pHeader && pHeader->id == LZMA_ID)
	{
		return LittleLong(pHeader->actualSize);
	}

	// unrecognized
	return 0;
}

unsigned int CLZMA::Uncompress(unsigned char* pInput, unsigned char* pOutput)
{
	return 0;
}
