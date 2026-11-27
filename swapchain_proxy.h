#pragma once
#include "native_client.h"
namespace smx {
class Swapchain final:public IDXGISwapChain4 {
 std::atomic<ULONG>refs{1};
 bool refreshSync=false;
 void adjustPresent(UINT& sync,UINT& flags) const {
  if(!refreshSync||!fgEnabled.load()||sync||flags&(DXGI_PRESENT_TEST|DXGI_PRESENT_DO_NOT_WAIT|DXGI_PRESENT_RESTART))return;
  sync=1; flags&=~DXGI_PRESENT_ALLOW_TEARING;
 }
public:
 std::atomic<bool> fgEnabled{false};
 ComPtr<IDXGISwapChain4>real;std::atomic<std::shared_ptr<Client>>client;
 Swapchain(IDXGISwapChain4*s,ID3D12CommandQueue*q,const fs::path&r):real(s),client(std::make_shared<Client>(q,r)){
  wchar_t value[4]{};refreshSync=GetEnvironmentVariableW(L"SMX_FFX_SYNC_TO_REFRESH",value,4)==1&&value[0]==L'1';
  HWND h=nullptr;if(SUCCEEDED(real->GetHwnd(&h)))client.load()->hwnd=h;
 }
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**out) override {
  if(!out)return E_POINTER;*out=nullptr;
  if(id==__uuidof(IUnknown)||id==__uuidof(IDXGIObject)||id==__uuidof(IDXGIDeviceSubObject)||id==__uuidof(IDXGISwapChain)||id==__uuidof(IDXGISwapChain1)||id==__uuidof(IDXGISwapChain2)||id==__uuidof(IDXGISwapChain3)||id==__uuidof(IDXGISwapChain4)){*out=static_cast<IDXGISwapChain4*>(this);AddRef();return S_OK;}
  return real->QueryInterface(id,out);
 }
 ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
 ULONG STDMETHODCALLTYPE Release()override{ULONG n=--refs;if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a,UINT b,const void*c)override{return real->SetPrivateData(a,b,c);}
 HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a,const IUnknown*b)override{return real->SetPrivateDataInterface(a,b);}
 HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a,UINT*b,void*c)override{return real->GetPrivateData(a,b,c);}
 HRESULT STDMETHODCALLTYPE GetParent(REFIID a,void**b)override{return real->GetParent(a,b);}
 HRESULT STDMETHODCALLTYPE GetDevice(REFIID a,void**b)override{return real->GetDevice(a,b);}
 HRESULT STDMETHODCALLTYPE Present(UINT sync,UINT flags)override{
  auto c=client.load();uint64_t id=c->frameId;c->capture(real.Get(),flags);adjustPresent(sync,flags);HRESULT h=real->Present(sync,flags);
  if(!(flags&DXGI_PRESENT_TEST))try{c->afterPresent(id);}catch(...){c->reportFailure("post-present retirement signal failed");}return h;
 }
 HRESULT STDMETHODCALLTYPE GetBuffer(UINT a,REFIID b,void**c)override{return real->GetBuffer(a,b,c);}
 HRESULT STDMETHODCALLTYPE SetFullscreenState(BOOL a,IDXGIOutput*b)override{return real->SetFullscreenState(a,b);}
 HRESULT STDMETHODCALLTYPE GetFullscreenState(BOOL*a,IDXGIOutput**b)override{return real->GetFullscreenState(a,b);}
 HRESULT STDMETHODCALLTYPE GetDesc(DXGI_SWAP_CHAIN_DESC*a)override{return real->GetDesc(a);}
 HRESULT STDMETHODCALLTYPE ResizeBuffers(UINT a,UINT b,UINT c,DXGI_FORMAT d,UINT e)override{
  auto old=client.load();try{old->drain();old->stopForResize();}catch(...){old->reportFailure("resize drain/stop failed");return DXGI_ERROR_WAS_STILL_DRAWING;}
  HRESULT h=real->ResizeBuffers(a,b,c,d,e);if(h==DXGI_ERROR_DEVICE_REMOVED||h==DXGI_ERROR_DEVICE_RESET){old->reportFailure("device removed during swapchain resize");}else{client.store(old->fresh());}return h;
 }
 HRESULT STDMETHODCALLTYPE ResizeTarget(const DXGI_MODE_DESC*a)override{return real->ResizeTarget(a);}
 HRESULT STDMETHODCALLTYPE GetContainingOutput(IDXGIOutput**a)override{return real->GetContainingOutput(a);}
 HRESULT STDMETHODCALLTYPE GetFrameStatistics(DXGI_FRAME_STATISTICS*a)override{return real->GetFrameStatistics(a);}
 HRESULT STDMETHODCALLTYPE GetLastPresentCount(UINT*a)override{return real->GetLastPresentCount(a);}
 HRESULT STDMETHODCALLTYPE GetDesc1(DXGI_SWAP_CHAIN_DESC1*a)override{return real->GetDesc1(a);}
 HRESULT STDMETHODCALLTYPE GetFullscreenDesc(DXGI_SWAP_CHAIN_FULLSCREEN_DESC*a)override{return real->GetFullscreenDesc(a);}
 HRESULT STDMETHODCALLTYPE GetHwnd(HWND*a)override{return real->GetHwnd(a);}
 HRESULT STDMETHODCALLTYPE GetCoreWindow(REFIID a,void**b)override{return real->GetCoreWindow(a,b);}
 HRESULT STDMETHODCALLTYPE Present1(UINT sync,UINT flags,const DXGI_PRESENT_PARAMETERS*params)override{
  auto c=client.load();uint64_t id=c->frameId;c->capture(real.Get(),flags);adjustPresent(sync,flags);HRESULT h=real->Present1(sync,flags,params);
  if(!(flags&DXGI_PRESENT_TEST))try{c->afterPresent(id);}catch(...){c->reportFailure("post-present retirement signal failed");}return h;
 }
 BOOL STDMETHODCALLTYPE IsTemporaryMonoSupported()override{return real->IsTemporaryMonoSupported();}
 HRESULT STDMETHODCALLTYPE GetRestrictToOutput(IDXGIOutput**a)override{return real->GetRestrictToOutput(a);}
 HRESULT STDMETHODCALLTYPE SetBackgroundColor(const DXGI_RGBA*a)override{return real->SetBackgroundColor(a);}
 HRESULT STDMETHODCALLTYPE GetBackgroundColor(DXGI_RGBA*a)override{return real->GetBackgroundColor(a);}
 HRESULT STDMETHODCALLTYPE SetRotation(DXGI_MODE_ROTATION a)override{return real->SetRotation(a);}
 HRESULT STDMETHODCALLTYPE GetRotation(DXGI_MODE_ROTATION*a)override{return real->GetRotation(a);}
 HRESULT STDMETHODCALLTYPE SetSourceSize(UINT a,UINT b)override{return real->SetSourceSize(a,b);}
 HRESULT STDMETHODCALLTYPE GetSourceSize(UINT*a,UINT*b)override{return real->GetSourceSize(a,b);}
 HRESULT STDMETHODCALLTYPE SetMaximumFrameLatency(UINT a)override{return real->SetMaximumFrameLatency(a);}
 HRESULT STDMETHODCALLTYPE GetMaximumFrameLatency(UINT*a)override{return real->GetMaximumFrameLatency(a);}
 HANDLE STDMETHODCALLTYPE GetFrameLatencyWaitableObject()override{return real->GetFrameLatencyWaitableObject();}
 HRESULT STDMETHODCALLTYPE SetMatrixTransform(const DXGI_MATRIX_3X2_F*a)override{return real->SetMatrixTransform(a);}
 HRESULT STDMETHODCALLTYPE GetMatrixTransform(DXGI_MATRIX_3X2_F*a)override{return real->GetMatrixTransform(a);}
 UINT STDMETHODCALLTYPE GetCurrentBackBufferIndex()override{return real->GetCurrentBackBufferIndex();}
 HRESULT STDMETHODCALLTYPE CheckColorSpaceSupport(DXGI_COLOR_SPACE_TYPE a,UINT*b)override{return real->CheckColorSpaceSupport(a,b);}
 HRESULT STDMETHODCALLTYPE SetColorSpace1(DXGI_COLOR_SPACE_TYPE a)override{return real->SetColorSpace1(a);}
 HRESULT STDMETHODCALLTYPE ResizeBuffers1(UINT a,UINT b,UINT c,DXGI_FORMAT d,UINT e,const UINT*f,IUnknown*const*g)override{
  auto old=client.load();try{old->drain();old->stopForResize();}catch(...){old->reportFailure("resize drain/stop failed");return DXGI_ERROR_WAS_STILL_DRAWING;}
  HRESULT h=real->ResizeBuffers1(a,b,c,d,e,f,g);if(SUCCEEDED(h))client.store(old->fresh());return h;
 }
 HRESULT STDMETHODCALLTYPE SetHDRMetaData(DXGI_HDR_METADATA_TYPE a,UINT b,void*c)override{return real->SetHDRMetaData(a,b,c);}
};
}

