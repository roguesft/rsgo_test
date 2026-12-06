/******************* Copyright (C) Mohamed Ashraf, All rights reserved. *****\
 *
 * FILE NAME: aswgo_posix_stubs.h
 * PROJECT: Alien Swarm: Global Offensive
 * AUTHOR: Mohamed Ashraf
 * DESCRIPTION: Stubs for Win32 functions
 * LAST EDIT: 05/02/2026
 *
 *Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the “Software”), to * deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/* or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
 *
 * ***************************************************************************/

// Make sure we aren't win32
#if !defined(_WIN32)
typedef const char *LPCSTR;

// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-rgbquad
typedef struct tagRGBQUAD {
    BYTE rgbBlue;
    BYTE rgbGreen;
    BYTE rgbRed;
    BYTE rgbReserved;
} RGBQUAD;

#define _alloca alloca

#ifndef _MAX_PATH
#define _MAX_PATH PATH_MAX
#ifndef MAX_PATH
#define MAX_PATH _MAX_PATH
#endif // MAX_PATH
#endif // _MAX_PATH

#endif
