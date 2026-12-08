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

#ifndef IUIEVENT_H
#define IUIEVENT_H

#pragma once

#include "iuipanel.h"
namespace panorama
{
    class IUIEvent
    {
    public:
        virtual void DESTROY() = 0;
        virtual void DESTROY2() = 0;
        virtual panorama::PanelHandle_t* GetTargetPanel(void); // 0xC
        virtual void SetTargetPanel(IUIPanel const *);
        virtual CPanoramaSymbol BROKEN_GetEventType(void);
        virtual bool CanBubble(void);
        virtual void Dispatch(CUtlAbstractDelegate);
        virtual void Copy(void);
        virtual void GetJavaScriptArgs(int *);//,v8::Handle<v8::Value> value);

        CPanoramaSymbol GetEventType(void)
        {
            return *( CPanoramaSymbol* )( ((uintptr_t)this) + 0xA );
        }
    };
}
#endif
