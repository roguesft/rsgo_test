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

#include "panorama/types.h"
#include "panorama/cpanel2d.h"
#include "panorama/iuievent.h"
#include "panorama/iuipanel.h"
#include "interfaces/interfaces.h"
#include "panorama/panoramauiengine.h"
#include <math.h>

#include "tier0/platform.h"
#include "tier1/interface.h"

using namespace panorama;
IPanoramaUIEngine* panoramadll = nullptr;
panorama::UIEngine* uiengine = nullptr;

AppSystemInfo_t s_pDependencies[] =
{
    { "panorama_text_pango", "PanoramaTextServices001" },
    { NULL, NULL } // required to terminate list
};

class CPanoramaUIEngine : public IPanoramaUIEngine
{
public:
    bool InitializePanorama()
    {
        module = Sys_LoadModule(
#if defined(POSIX)
            "panorama_original_client.so"
#else
            "panorama_original.dll"
#endif
        );

        if (!module)
            return false;

        CreateInterfaceFn factory = Sys_GetFactory(module);

        if (!factory)
            return false;

        panoramadll = static_cast<IPanoramaUIEngine*>(factory(PANORAMAUI_ENGINE_INTERFACE_VERSION, nullptr));

        if (!panoramadll)
            return false;

        uiengine = panoramadll->AccessUIEngine();

        return uiengine != nullptr;
    }

    void SetupUIEngine()
    {
        if (panoramadll)
            panoramadll->SetupUIEngine();
    }

    void ShutdownUIEngine()
    {
        if (panoramadll)
            panoramadll->ShutdownUIEngine();
    }

    panorama::UIEngine* AccessUIEngine()
    {
        return uiengine;
    }

    void HandleInputEvent(const InputEvent_t &par1, const CUtlVector<panorama::IUIWindow *> &par2, bool par3)
    {
        if (panoramadll)
            panoramadll->HandleInputEvent(par1, par2, par3);
    }

    void SetIMEAllowed( bool bAllowed )
    {
        if (panoramadll)
            panoramadll->SetIMEAllowed(bAllowed);
    }
    int DeleteClosedWindows()
    {
        if (panoramadll)
            return panoramadll->DeleteClosedWindows();
        return NULL;
    }
    IDirect3DDevice9* GetD3Device()
    {
        if (panoramadll)
            return panoramadll->GetD3Device();
        return NULL;
    }
    void SetD3Device( IDirect3DDevice9* device )
    {
        if (panoramadll)
            panoramadll->SetD3Device(device);
    }
    void AddDeviceDependentObject( IShaderDeviceDependentObject *pObject )
    {
        if (panoramadll)
            panoramadll->AddDeviceDependentObject(pObject);
    }
    void RemoveDeviceDependentObject( IShaderDeviceDependentObject *pObject )
    {
        if (panoramadll)
            panoramadll->RemoveDeviceDependentObject(pObject);
    }

    // Here's where the app systems get to learn about each other
    virtual bool Connect( CreateInterfaceFn factory )
    {
        if(!InitializePanorama())
        {
            return false;
        }
        return panoramadll->Connect(factory);

    }
    virtual void Disconnect() { panoramadll->Disconnect(); }

    // Here's where systems can access other interfaces implemented by this object
    // Returns NULL if it doesn't implement the requested interface
    virtual void *QueryInterface( const char *pInterfaceName ) { return panoramadll->QueryInterface(pInterfaceName); }

    // Init, shutdown
    virtual InitReturnVal_t Init()
    {
        if(!InitializePanorama())
        {
            return NULL;
        }
        return panoramadll->Init();
    }
    virtual void Shutdown() { panoramadll->Shutdown(); }

    virtual const AppSystemInfo_t* GetDependencies() { return s_pDependencies; }
    virtual AppSystemTier_t GetTier() { return APP_SYSTEM_TIER_OTHER; }

    virtual void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )
    {
        ReconnectInterface( factory, pInterfaceName );
    }

private:
    CSysModule* module;
};

CPanoramaUIEngine s_PanoramaUIEngine;
CPanoramaUIEngine *g_pPanoramaUIEngineImpl = &s_PanoramaUIEngine;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CPanoramaUIEngine, IPanoramaUIEngine, PANORAMAUI_ENGINE_INTERFACE_VERSION, s_PanoramaUIEngine )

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
