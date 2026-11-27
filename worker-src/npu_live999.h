/* R999 experimental live NPU cut, original release remains unchanged. */
#include "../npu998/npu_island998.h"
#include "../npu997/npu_backend997.h"
static int npuMode999=-1;
int smx_npu_enabled999(void){const char*s=getenv("SMX_NPU_MODE999");if(s&&strcmp(s,"gpu")){fprintf(stderr,"R1012 GPU-only candidate rejects NPU mode; no fallback or hidden offload\n");exit(78);}npuMode999=0;return 0;}
static int npuMapBuffer999(unsigned b){return smx_npu_enabled999()&&(b==52||(npuMode999==1?b==47:npuMode999==2?b==45||b==2:b==2||b==27||b==35||b==37||b==45));}
static HMODULE npuDll999;static void*npuHandle999;static LONG npuBusy999;
static uint8_t*npuLutSuffix999;static size_t npuLutSize999;static void*npuFeature999,*npuTarget999,*npuScratch999,*npuSkip999;
static SmxBuffer998 npuIn999[3],npuOut999;
static uint16_t npuFp8Lut999[256];
typedef void*(*Create997f)(const char*,int,void*,size_t,void*,size_t,int,char*,size_t);
typedef int(*Run997f)(void*,SmxNpu997Timing*,char*,size_t);
typedef void(*Destroy999f)(void*);
typedef void*(*Create998f)(const char*,const SmxBuffer998*,size_t,const SmxBuffer998*,size_t,int,char*,size_t);
typedef int(*Run998f)(void*,SmxTime998*,char*,size_t);
static Run997f npuRun997f;static Run998f npuRun998f;static Destroy999f npuDestroy999f;
static VkCommandBuffer npuPrefix999[2],npuPost999[2];static VkQueryPool npuPhase999[2];static FILE*npuLog999;static unsigned npuOrdinal999;static float npuPeriod999;
VkCommandBuffer smx_npu_post999(unsigned slot){return slot<2?npuPost999[slot]:VK_NULL_HANDLE;}
static double npuQpc999(void){LARGE_INTEGER t,f;QueryPerformanceCounter(&t);QueryPerformanceFrequency(&f);return 1000.*t.QuadPart/f.QuadPart;}

static VkCommandBuffer npuSegments1000[2][4];
VkCommandBuffer smx_npu_segment1000(unsigned slot,unsigned cut){return slot<2&&cut<4?npuSegments1000[slot][cut]:VK_NULL_HANDLE;}
int smx_npu_mode1000(void){return smx_npu_enabled999();}
static void*npuHandles1000[3];static SmxBuffer998 npuInputs1000[3][3],npuOutputs1000[3];static GraphBuffer*npuBuffers1000;static uint8_t npuEncode1000[65536];static int npuPorts1000[3]={1,2,3};
static void npuCreate1000(GraphBuffer*bs){
 npuBuffers1000=bs;const char*dir=getenv("SMX_NPU_MODELDIR1000"),*lut=getenv("SMX_NPU_ENCODE1000");if(!dir||!lut)exit(78);FILE*f=fopen(lut,"rb");if(!f||fread(npuEncode1000,1,65536,f)!=65536||fgetc(f)!=EOF)exit(78);fclose(f);
 const char*names[3]={"encoder-c8hw8.xml","bridge-c8hw8.xml","decoder-native-fused.xml"};size_t sizes[3][3]={{5308416,0,0},{851968,851968,0},{573440,573440,331776}},outsize[3]={663552,331776,663552};
 Create998f create=(Create998f)GetProcAddress(npuDll999,"smx_npu998_create");npuRun998f=(Run998f)GetProcAddress(npuDll999,"smx_npu998_run");npuDestroy999f=(Destroy999f)GetProcAddress(npuDll999,"smx_npu998_destroy");if(!create||!npuRun998f||!npuDestroy999f)exit(78);
 for(int c=0;c<3;c++){for(int i=0;i<npuPorts1000[c];i++){npuInputs1000[c][i].bytes=sizes[c][i];npuInputs1000[c][i].data=(c==0&&getenv("SMX_NPU_CPUVA1000")&&atoi(getenv("SMX_NPU_CPUVA1000")))?bs[2].gpu.mapped:VirtualAlloc(NULL,sizes[c][i],MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!npuInputs1000[c][i].data)exit(78);}npuOutputs1000[c].bytes=outsize[c];npuOutputs1000[c].data=VirtualAlloc(NULL,outsize[c],MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!npuOutputs1000[c].data)exit(78);char model[4096],err[4096]={0};snprintf(model,sizeof(model),"%s/%s",dir,names[c]);npuHandles1000[c]=create(model,npuInputs1000[c],npuPorts1000[c],npuOutputs1000+c,1,getenv("SMX_NPU_CPUVA1000")?atoi(getenv("SMX_NPU_CPUVA1000")):0,err,sizeof(err));if(!npuHandles1000[c]){fprintf(stderr,"NPU1000 create cut%d %s\n",c,err);exit(78);}}
 const char*decode=getenv("SMX_NPU_FP8_LUT999");f=decode?fopen(decode,"rb"):NULL;if(!f||fread(npuFp8Lut999,1,512,f)!=512||fgetc(f)!=EOF)exit(78);fclose(f);npuHandle999=npuHandles1000[2];
}
int smx_npu_cut1000(unsigned slot,unsigned c,uint64_t first,uint64_t second,double wait){
 if(c>2||slot>1||InterlockedCompareExchange(&npuBusy999,1,0))return -1;
 if(GetFileAttributesA("STOP")!=INVALID_FILE_ATTRIBUTES){InterlockedExchange(&npuBusy999,0);return -1;}double t=npuQpc999(),start=t;char err[4096]={0};SmxBuffer998*in=npuInputs1000[c];SmxBuffer998*out=npuOutputs1000+c;
 if(c==0){if(in[0].data!=npuBuffers1000[2].gpu.mapped)memcpy(in[0].data,npuBuffers1000[2].gpu.mapped,5308416);}else{size_t count=c==1?104:35,span=c==1?4096:8192,stride=c==1?66560:163840,base=c==1?332032:166144,res=c==1?4096:24576;const uint8_t*s=npuBuffers1000[c==1?35:45].gpu.mapped;for(size_t w=0;w<count;w++){const uint8_t*a=s+base+w*stride;for(size_t j=0;j<span;j++)((uint16_t*)in[0].data)[w*span+j]=npuFp8Lut999[a[j]];memcpy((uint8_t*)in[1].data+w*span*2,a+res,span*2);}if(c==2)memcpy(in[2].data,(uint8_t*)npuBuffers1000[2].gpu.mapped+5308416,331776);}
 for(int k=0;k<npuPorts1000[c];k++)for(size_t j=0;j<in[k].bytes/2;j++)if((((uint16_t*)in[k].data)[j]&0x7c00)==0x7c00){InterlockedExchange(&npuBusy999,0);return -1;}double gather=npuQpc999()-t;t=npuQpc999();SmxTime998 timing={0};int rc=npuRun998f(npuHandles1000[c],&timing,err,sizeof(err));double request=npuQpc999()-t;t=npuQpc999();
 if(!rc){for(size_t j=0;j<out->bytes/2;j++)if((((uint16_t*)out->data)[j]&0x7c00)==0x7c00){rc=-1;break;}if(!rc){if(c<2){uint8_t*d=npuBuffers1000[c==0?27:37].gpu.mapped;for(size_t j=0;j<out->bytes/2;j++)d[j]=npuEncode1000[((uint16_t*)out->data)[j]];}else memcpy(npuTarget999,out->data,out->bytes);}}
 if(!rc&&memcmp(npuLutSuffix999,(uint8_t*)npuTarget999+663552,npuLutSize999))rc=-1;
 if(npuLog999){fprintf(npuLog999,"{\"event\":\"npu_cut1000\",\"cut\":%u,\"slot\":%u,\"first\":%llu,\"second\":%llu,\"prefix_wait_ms\":%.6f,\"gather_ms\":%.6f,\"request_ms\":%.6f,\"npu_wait_ms\":%.6f,\"scatter_ms\":%.6f,\"cut_wall_ms\":%.6f,\"rc\":%d}\n",c,slot,(unsigned long long)first,(unsigned long long)second,wait,gather,request,timing.npu_ms,npuQpc999()-t,npuQpc999()-start,rc);if((++npuOrdinal999%30)==0||rc)fflush(npuLog999);}if(rc)fprintf(stderr,"NPU1000 error cut%u %s; transaction poisoned\n",c,err);InterlockedExchange(&npuBusy999,0);return rc;
}
static void npuInit999(GraphBuffer*bs,GraphNode*ns,uint32_t nn){
 if(!smx_npu_enabled999()||npuHandle999)return;
 if(nn!=300||interopContext.width<64||interopContext.height<64||interopContext.width>3840||interopContext.height>2160||strcmp(ns[295].name,"depth-to-space")||strcmp(ns[298].name,"conv-23")||bs[52].size!=3032196||!bs[52].gpu.mapped||getenv("SMX_FINE_TIMING")||getenv("SMX_BLOCK851")||getenv("SMX_AB_FUSION842")||getenv("SMX_MEMORY_TYPE")){fprintf(stderr,"NPU999 bounded static subgraph layout/extent contract failed\n");exit(78);}
 const char*dll=getenv("SMX_NPU_DLL999"),*model=getenv("SMX_NPU_MODEL999");if(!dll||!model){fprintf(stderr,"NPU999 model/DLL required\n");exit(78);}
 npuTarget999=bs[52].gpu.mapped;npuLutSize999=bs[52].size-663552;npuLutSuffix999=malloc(npuLutSize999);if(!npuLutSuffix999)exit(78);memcpy(npuLutSuffix999,(uint8_t*)npuTarget999+663552,npuLutSize999);
 npuDll999=LoadLibraryExA(dll,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);if(!npuDll999){fprintf(stderr,"NPU999 load error %lu\n",GetLastError());exit(78);}
 fprintf(stderr,"NPU999 creating model=%s dll=%s\n",model,dll);fflush(stderr);char err[4096]={0};double begin=npuQpc999();
 if(npuMode999==3){npuCreate1000(bs);}
 else if(npuMode999==1){
  if(!bs[47].gpu.mapped)exit(78);npuFeature999=bs[47].gpu.mapped;
  Create997f create=(Create997f)GetProcAddress(npuDll999,"smx_npu997_create");npuRun997f=(Run997f)GetProcAddress(npuDll999,"smx_npu997_run");npuDestroy999f=(Destroy999f)GetProcAddress(npuDll999,"smx_npu997_destroy");if(!create||!npuRun997f||!npuDestroy999f)exit(78);
  npuHandle999=create(model,2,npuFeature999,331776,npuTarget999,663552,0,err,sizeof(err));
 }else{
  if(!bs[45].gpu.mapped||!bs[2].gpu.mapped||ns[295].off[1]!=5308416)exit(78);
  npuScratch999=bs[45].gpu.mapped;npuSkip999=(uint8_t*)bs[2].gpu.mapped+5308416;
  size_t sizes[3]={573440,573440,331776};for(int i=0;i<3;i++){npuIn999[i].bytes=sizes[i];npuIn999[i].data=VirtualAlloc(NULL,sizes[i],MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!npuIn999[i].data)exit(78);}
  npuOut999.bytes=663552;npuOut999.data=VirtualAlloc(NULL,663552,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!npuOut999.data)exit(78);
  const char*lutpath=getenv("SMX_NPU_FP8_LUT999");FILE*f=lutpath?fopen(lutpath,"rb"):NULL;if(!f||fread(npuFp8Lut999,1,512,f)!=512||fgetc(f)!=EOF)exit(78);fclose(f);
  Create998f create=(Create998f)GetProcAddress(npuDll999,"smx_npu998_create");npuRun998f=(Run998f)GetProcAddress(npuDll999,"smx_npu998_run");npuDestroy999f=(Destroy999f)GetProcAddress(npuDll999,"smx_npu998_destroy");if(!create||!npuRun998f||!npuDestroy999f)exit(78);
  npuHandle999=create(model,npuIn999,3,&npuOut999,1,0,err,sizeof(err));
 }
 if(!npuHandle999){fprintf(stderr,"NPU999 create failed %s\n",err);exit(78);}
 npuLog999=fopen("app-npu999.jsonl","wb");npuOrdinal999=0;npuPeriod999=interopContext.timestampPeriod;
 fprintf(stderr,"NPU999 ready mode=%d create_ms=%.6f graph_prefix_end=%u final_warp=299 captured_display_not_yet_started=1\n",npuMode999,npuQpc999()-begin,npuMode999==1?295:282);
}
int smx_npu_run999(unsigned slot,uint64_t first,uint64_t second,double prefix_ms){
 if(!npuHandle999||slot>1||InterlockedCompareExchange(&npuBusy999,1,0))return -1;
 char err[4096]={0};double begin=npuQpc999(),gather=0,request=0,npu=0,pack=0;int rc=0;
 if(GetFileAttributesA("STOP")!=INVALID_FILE_ATTRIBUTES){InterlockedExchange(&npuBusy999,0);return -1;}
 if(npuMode999==1){SmxNpu997Timing t={0};rc=npuRun997f(npuHandle999,&t,err,sizeof(err));gather=t.unpack_ms;npu=t.npu_ms;pack=t.validate_pack_ms;request=t.service_ms;}
 else{
  const uint8_t*scratch=npuScratch999;for(size_t w=0;w<35;w++){size_t at=166144+w*163840;for(size_t j=0;j<8192;j++)((uint16_t*)npuIn999[0].data)[w*8192+j]=npuFp8Lut999[scratch[at+j]];memcpy((uint8_t*)npuIn999[1].data+w*16384,scratch+at+24576,16384);}memcpy(npuIn999[2].data,npuSkip999,331776);
  for(int i=0;i<3;i++)for(size_t j=0;j<npuIn999[i].bytes/2;j++)if((((uint16_t*)npuIn999[i].data)[j]&0x7c00)==0x7c00){InterlockedExchange(&npuBusy999,0);return -1;}
  gather=npuQpc999()-begin;SmxTime998 t={0};double b=npuQpc999();rc=npuRun998f(npuHandle999,&t,err,sizeof(err));request=npuQpc999()-b;npu=t.npu_ms;pack=t.validate_copy_ms;
  if(!rc)memcpy(npuTarget999,npuOut999.data,663552);
 }
 if(!rc&&memcmp(npuLutSuffix999,(uint8_t*)npuTarget999+663552,npuLutSize999)){strcpy_s(err,sizeof(err),"LUT tail changed");rc=-1;}
 FILE*f=npuLog999;if(f){fprintf(f,"{\"event\":\"npu_cut\",\"mode\":%d,\"slot\":%u,\"first\":%llu,\"second\":%llu,\"prefix_wait_wall_ms\":%.6f,\"cut_host_wall_ms\":%.6f,\"gather_ms\":%.6f,\"request_api_wall_ms\":%.6f,\"npu_wait_wall_ms\":%.6f,\"validate_pack_ms\":%.6f,\"rc\":%d,\"scope\":\"live cut; final display not implied\"}\n",npuMode999,slot,(unsigned long long)first,(unsigned long long)second,prefix_ms,npuQpc999()-begin,gather,request,npu,pack,rc);if((++npuOrdinal999%30)==0||rc)fflush(f);}
 if(rc)fprintf(stderr,"NPU999 run failed %s; no GPU consumer after error\n",err);
 InterlockedExchange(&npuBusy999,0);return rc;
}

void smx_npu_complete999(unsigned slot,uint64_t frame){
 if(slot>1||!npuPhase999[slot]||!npuLog999)return;
 uint64_t t[8]={0};unsigned count=npuMode999==3?8:4;VkResult rc=vkGetQueryPoolResults(device,npuPhase999[slot],0,count,count*sizeof(uint64_t),t,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT);
 if(rc!=VK_SUCCESS){fprintf(stderr,"NPU999 phase query failed=%d; no fabricated durations\n",rc);return;}
 double scale=npuPeriod999*1e-6;
 if(npuMode999==3){fprintf(npuLog999,"{\"event\":\"three_island_device_spans\",\"frame\":%llu,\"gpu_ms\":[%.6f,%.6f,%.6f,%.6f],\"gaps_ms\":[%.6f,%.6f,%.6f]}\n",(unsigned long long)frame,(t[1]-t[0])*scale,(t[3]-t[2])*scale,(t[5]-t[4])*scale,(t[7]-t[6])*scale,(t[2]-t[1])*scale,(t[4]-t[3])*scale,(t[6]-t[5])*scale);return;}
 fprintf(npuLog999,"{\"event\":\"gpu_npu_spans\",\"frame\":%llu,\"slot\":%u,\"gpu_prefix_span_ms\":%.6f,\"offdevice_and_resubmit_gap_ms\":%.6f,\"gpu_warp_span_ms\":%.6f,\"scope\":\"device timestamp spans include preemption and stalls; gap is not pure NPU time\"}\n",(unsigned long long)frame,slot,(t[1]-t[0])*scale,(t[2]-t[1])*scale,(t[3]-t[2])*scale);
}
static void npuDrop999(void){if(npuMode999==3){npuHandle999=NULL;for(int c=0;c<3;c++){if(npuHandles1000[c]){npuDestroy999f(npuHandles1000[c]);npuHandles1000[c]=NULL;}for(int i=0;i<npuPorts1000[c];i++)if(npuInputs1000[c][i].data&&npuInputs1000[c][i].data!=npuBuffers1000[2].gpu.mapped)VirtualFree(npuInputs1000[c][i].data,0,MEM_RELEASE);if(npuOutputs1000[c].data)VirtualFree(npuOutputs1000[c].data,0,MEM_RELEASE);}}if(npuLog999){fflush(npuLog999);fclose(npuLog999);npuLog999=NULL;}for(unsigned i=0;i<2;i++)if(npuPhase999[i]){vkDestroyQueryPool(device,npuPhase999[i],NULL);npuPhase999[i]=VK_NULL_HANDLE;}if(npuHandle999){npuDestroy999f(npuHandle999);npuHandle999=NULL;}if(npuDll999){FreeLibrary(npuDll999);npuDll999=NULL;}free(npuLutSuffix999);npuLutSuffix999=NULL;for(int i=0;i<3;i++)if(npuIn999[i].data){VirtualFree(npuIn999[i].data,0,MEM_RELEASE);npuIn999[i].data=NULL;}if(npuOut999.data){VirtualFree(npuOut999.data,0,MEM_RELEASE);npuOut999.data=NULL;}}
