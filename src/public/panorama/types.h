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
#ifndef TYPES_H
#define TYPES_H
#pragma once

#include "tier1/utldelegateimpl.h"
#include "tier0/platform.h"

#ifdef GNUC
#pragma GCC diagnostic pop
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-local-typedefs"
#pragma GCC diagnostic ignored "-Wreorder"
#endif

namespace panorama
{
    class CPanel2D;

    class IUIPanel;
    class IUIEvent;
    class IUIEngineFrameListener;
    class IUIPanelStyle;
    class IUIJSObject;
    class IUIWindow;
    class IUISettings;
    class IUITextLayout;
    class IUIInputEngine;
    class IUILocalize;
    class IUISoundSystem;
    class IUISettings;
    class IUILayoutManager;
    class IUIFileSystem;
    class IUIPanelClient;

    // E Prefix for enums?
    class EFontStyle;
    class EFontWeight;
    class ETextAlign;
    class EPanelRepaint;
    class EStyleRepaint;
    class EStyleFlags;
    class EFocusMoveDirection;
    class EMouseCanActivate;
    class EAnimationTimingFunction;
    class EAnimationDirection;

    class CUILength;
    class CLayoutFile;
    typedef unsigned short CPanoramaSymbol;
    typedef unsigned long long PanelHandle_t;
    class CJSONWebAPIParams;
    class UIEventFactory;
    class EPanelEventSource_t;
    class CPanel2DFactory;
    class RegisterJSType_t;
    class RegisterJSScopeInfo_t;
    class RegisterJSEntryInfo_t;
    class KeyData_t;
    class GamePadData_t;
    class MouseData_t;

    class PanelWrapper{
    public:
        void* vtable;
        IUIPanel* panel;
    };


    struct ScrollBehavior_t;
}
#endif
