#pragma once
#include "probe_policy1063.hpp"
inline void configureCapturePriority1063(ID3D11Device*device,bool requested){
 Microsoft::WRL::ComPtr<IDXGIDevice> dx;HRESULT qi=device->QueryInterface(IID_PPV_ARGS(&dx));INT before=0,after=0;HRESULT hb=E_NOINTERFACE,hs=S_FALSE,ha=E_NOINTERFACE;
 if(SUCCEEDED(qi)){hb=dx->GetGPUThreadPriority(&before);if(requested&&SUCCEEDED(hb))hs=dx->SetGPUThreadPriority(1);ha=dx->GetGPUThreadPriority(&after);}
 FILE*f=smx_log_fopen989("app-capture-priority1063.json","wb");if(!f)throw std::runtime_error("R1063 capture priority receipt unavailable");smx_log_fprintf989(f,"{\"requested\":%s,\"device_interface_hr\":%ld,\"before_hr\":%ld,\"before\":%d,\"set_called\":%s,\"set_hr\":%ld,\"after_hr\":%ld,\"after\":%d,\"requested_relative\":1,\"absolute_flag\":false,\"own_capture_device_only\":true,\"power_or_XMX_claim\":false}\n",requested?"true":"false",long(qi),long(hb),before,requested&&SUCCEEDED(hb)?"true":"false",long(hs),long(ha),after);smx_log_fclose989(f);
 if(requested&&(FAILED(qi)||FAILED(hb)||FAILED(hs)||FAILED(ha)||after!=1))throw std::runtime_error("R1063 own capture priority could not be verified; no fallback");
}
