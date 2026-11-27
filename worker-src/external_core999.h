static int phaseEnd851(unsigned i){static const unsigned ends[13]={1,17,58,99,140,181,182,210,238,266,294,298,299};for(int j=0;j<13;j++)if(i==ends[j])return j;return -1;}
typedef struct {const char*first;const char*last;const char*shader;} FusionSpec842;
static const FusionSpec842 fusionSpecs842[]={
{"parallel837-0-0","parallel837-0-1","shaders/sequence841_sg32_o_0.spv"},
{"parallel837-0-2","parallel837-0-3","shaders/sequence841_sg32_o_1.spv"},
{"parallel837-0-6","parallel837-0-7","shaders/sequence841_sg32_o_2.spv"},
{"parallel837-0-8","parallel837-0-9","shaders/sequence841_sg32_o_3.spv"},
{"parallel837-0-10","parallel837-0-11","shaders/sequence841_sg32_o_4.spv"},
{"parallel837-1-0","parallel837-1-1","shaders/const903_sg32_o_d07ae1105a44.spv"},
{"parallel837-1-2","parallel837-1-3","shaders/const903_sg32_o_f3bcf74da4ab.spv"},
{"parallel837-1-4","parallel837-1-5","shaders/const903_sg32_o_10cfafcc6d1c.spv"},
{"parallel837-1-6","parallel837-1-7","shaders/const903_sg32_o_6c10873ba8d7.spv"},
{"parallel837-1-8","parallel837-1-9","shaders/const903_sg32_o_3cec81996bde.spv"},
{"parallel837-2-0","parallel837-2-1","shaders/sequence841_sg32_o_10.spv"},
{"parallel837-2-2","parallel837-2-3","shaders/sequence841_sg32_o_11.spv"},
{"parallel837-2-6","parallel837-2-7","shaders/sequence841_sg32_o_12.spv"},
{"parallel837-2-8","parallel837-2-9","shaders/sequence841_sg32_o_13.spv"},
{"parallel837-2-10","parallel837-2-11","shaders/sequence841_sg32_o_14.spv"},
{"parallel837-3-0","parallel837-3-1","shaders/const903_sg32_o_39eea302d72d.spv"},
{"parallel837-3-2","parallel837-3-3","shaders/const903_sg32_o_36368ad0bffb.spv"},
{"parallel837-3-4","parallel837-3-5","shaders/const903_sg32_o_ee30c00b6683.spv"},
{"parallel837-3-6","parallel837-3-7","shaders/const903_sg32_o_e01075c6d849.spv"},
{"parallel837-3-8","parallel837-3-9","shaders/const903_sg32_o_9e1843c2a45d.spv"},
{"parallel837-4-0","parallel837-4-1","shaders/sequence841_sg32_o_20.spv"},
{"parallel837-4-2","parallel837-4-3","shaders/sequence841_sg32_o_21.spv"},
{"parallel837-4-6","parallel837-4-7","shaders/sequence841_sg32_o_22.spv"},
{"parallel837-4-8","parallel837-4-9","shaders/sequence841_sg32_o_23.spv"},
{"parallel837-4-10","parallel837-4-11","shaders/sequence841_sg32_o_24.spv"},
{"parallel837-5-0","parallel837-5-1","shaders/const903_sg32_o_8fba62539b05.spv"},
{"parallel837-5-2","parallel837-5-3","shaders/const903_sg32_o_736a7a9cc7b0.spv"},
{"parallel837-5-4","parallel837-5-5","shaders/const903_sg32_o_9f7887ff1e96.spv"},
{"parallel837-5-6","parallel837-5-7","shaders/const903_sg32_o_6b56408187cb.spv"},
{"parallel837-5-8","parallel837-5-9","shaders/const903_sg32_o_6efbbeba5344.spv"},
{"parallel837-6-0","parallel837-6-1","shaders/sequence841_sg32_o_30.spv"},
{"parallel837-6-2","parallel837-6-3","shaders/sequence841_sg32_o_31.spv"},
{"parallel837-6-6","parallel837-6-7","shaders/sequence841_sg32_o_32.spv"},
{"parallel837-6-8","parallel837-6-9","shaders/sequence841_sg32_o_33.spv"},
{"parallel837-6-10","parallel837-6-11","shaders/sequence841_sg32_o_34.spv"},
{"parallel837-7-0","parallel837-7-1","shaders/const903_sg32_o_b9834804a3ed.spv"},
{"parallel837-7-2","parallel837-7-3","shaders/const903_sg32_o_c0b5c403d403.spv"},
{"parallel837-7-4","parallel837-7-5","shaders/const903_sg32_o_31ad4cb75eba.spv"},
{"parallel837-7-6","parallel837-7-7","shaders/const903_sg32_o_682932ea9b3d.spv"},
{"parallel837-7-8","parallel837-7-9","shaders/const903_sg32_o_517b2904994f.spv"},
};
typedef struct ExternalCoreState {
 GraphBuffer*graphBuffers;GraphNode*nodes;GraphPipeline*pipelines;uint32_t nn,qi;int fine;
 VkDescriptorSetLayout buffers;VkPipelineCache cache;
 VkQueryPool asyncQueries905;VkDescriptorSet imageSet;VkDescriptorSetLayout images;VkDescriptorPool descriptors;VkPipelineLayout layout;
 VkPipeline fused842[40];VkShaderModule fusedModules842[40];VkCommandBuffer baseline839;VkCommandBuffer warp1093[4];VkPipeline reference1100;VkShaderModule referenceModule1100;VkPipeline expWarp860;VkShaderModule expModule860;VkPipeline first,last;VkSampler sampler;VkShaderModule firstModule,lastModule;VkCommandPool pool;
} ExternalCoreState;
static ExternalCoreState directCoreStates[2];static unsigned directCoreIndex;
#define directCoreState directCoreStates[directCoreIndex]
static VkPipeline external_pipeline(const char*path,VkShaderModule*module,unsigned subgroup){
 void*code;size_t size=read_file(path,&code);
 VkShaderModuleCreateInfo sci={VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};sci.codeSize=size;sci.pCode=code;
 CHECK(vkCreateShaderModule(device,&sci,NULL,module));free(code);
 VkPipelineShaderStageRequiredSubgroupSizeCreateInfo sgi={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO};sgi.requiredSubgroupSize=subgroup;
 VkComputePipelineCreateInfo pci={VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};pci.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
 pci.stage.pNext=&sgi;pci.stage.flags=VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT;pci.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;pci.stage.module=*module;pci.stage.pName="main";pci.layout=directCoreState.layout;
 VkPipeline p;CHECK(vkCreateComputePipelines(device,directCoreState.cache,1,&pci,NULL,&p));return p;
}
static int bind_external_images(const VkImageView*views){
 npuInit999(directCoreState.graphBuffers,directCoreState.nodes,directCoreState.nn);
 if(directCoreIndex>1||directCoreState.pool)return -1;
 VkDescriptorSetLayoutBinding bindings[3]={0};
 for(uint32_t i=0;i<3;i++){bindings[i].binding=i;bindings[i].descriptorType=i<2?VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;bindings[i].descriptorCount=1;bindings[i].stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;}
 VkDescriptorSetLayoutCreateInfo li={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};li.bindingCount=3;li.pBindings=bindings;CHECK(vkCreateDescriptorSetLayout(device,&li,NULL,&directCoreState.images));
 VkDescriptorSetLayout layouts[2]={directCoreState.buffers,directCoreState.images};
 VkPushConstantRange push={VK_SHADER_STAGE_COMPUTE_BIT,0,64};VkPipelineLayoutCreateInfo pi={VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pi.setLayoutCount=2;pi.pSetLayouts=layouts;pi.pushConstantRangeCount=1;pi.pPushConstantRanges=&push;CHECK(vkCreatePipelineLayout(device,&pi,NULL,&directCoreState.layout));
 VkDescriptorPoolSize ps[2]={{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,2},{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1}};VkDescriptorPoolCreateInfo dp={VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dp.maxSets=1;dp.poolSizeCount=2;dp.pPoolSizes=ps;CHECK(vkCreateDescriptorPool(device,&dp,NULL,&directCoreState.descriptors));
 VkDescriptorSetAllocateInfo da={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};da.descriptorPool=directCoreState.descriptors;da.descriptorSetCount=1;da.pSetLayouts=&directCoreState.images;VkDescriptorSet set;CHECK(vkAllocateDescriptorSets(device,&da,&set));directCoreState.imageSet=set;
 VkSamplerCreateInfo si={VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};si.magFilter=si.minFilter=VK_FILTER_LINEAR;si.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;si.addressModeU=si.addressModeV=si.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;si.maxLod=0;CHECK(vkCreateSampler(device,&si,NULL,&directCoreState.sampler));
 VkDescriptorImageInfo ii[3]={0};VkWriteDescriptorSet writes[3]={0};
 for(uint32_t i=0;i<3;i++){ii[i].imageView=views[i];if(i<2)ii[i].sampler=directCoreState.sampler;ii[i].imageLayout=VK_IMAGE_LAYOUT_GENERAL;writes[i].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;writes[i].dstSet=set;writes[i].dstBinding=i;writes[i].descriptorCount=1;writes[i].descriptorType=bindings[i].descriptorType;writes[i].pImageInfo=&ii[i];}
 vkUpdateDescriptorSets(device,3,writes,0,NULL);
 directCoreState.first=external_pipeline(getenv("SMX_NATIVE_DOWNSCALE")?"shaders/native830-down.spv":"shaders/sampled1080-down.spv",&directCoreState.firstModule,16);const char*warpFlavor=getenv("SMX_WARP_FLAVOR");const char*warpPath="shaders/sampled1080-warp.spv";
 if(warpFlavor&&!strcmp(warpFlavor,"native-final"))warpPath="shaders/sampled1080-warp-bgra.spv";
 if(warpFlavor&&!strcmp(warpFlavor,"native-flow"))warpPath="shaders/native830-warp.spv";
 directCoreState.last=external_pipeline(warpPath,&directCoreState.lastModule,16);int ab860=getenv("SMX_AB_WARP860")!=NULL,exp860=ab860||getenv("SMX_EXP_WARP860")!=NULL;if(exp860)directCoreState.expWarp860=external_pipeline("shaders/native860-warp-exp.spv",&directCoreState.expModule860,16);
 VkCommandPoolCreateInfo cp={VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cp.queueFamilyIndex=directCoreState.qi;CHECK(vkCreateCommandPool(device,&cp,NULL,&directCoreState.pool));
 int fusion842=getenv("SMX_AB_FUSION842")!=NULL||getenv("SMX_FUSE842")!=NULL;if(fusion842&&directCoreState.fine){fprintf(stderr,"Fusion A/B is aggregate-only; disable fine profiling\n");return -1;}
 if(fusion842)for(unsigned j=0;j<40;j++)directCoreState.fused842[j]=external_pipeline(fusionSpecs842[j].shader,&directCoreState.fusedModules842[j],32);
 unsigned variants839=(getenv("SMX_AB_BARRIERS839")||getenv("SMX_AB_FUSION842")||ab860)?2:1;for(unsigned variant839=0;variant839<variants839;variant839++){forceBarriers839=variant839==1&&!fusion842;unsigned merged842=0;
 VkCommandBufferAllocateInfo ca={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=directCoreState.pool;ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ca.commandBufferCount=1;VkCommandBuffer cmd;CHECK(vkAllocateCommandBuffers(device,&ca,&cmd));
 VkCommandBufferBeginInfo begin={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};CHECK(vkBeginCommandBuffer(cmd,&begin));
 
 if(!directCoreState.asyncQueries905){directCoreState.asyncQueries905=interopContext.queries;
 if(directCoreIndex==1&&getenv("SMX_PIPELINE905")){VkQueryPoolCreateInfo q={VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};q.queryType=VK_QUERY_TYPE_TIMESTAMP;q.queryCount=interopContext.queryCount;CHECK(vkCreateQueryPool(device,&q,NULL,&directCoreState.asyncQueries905));}}
 vkCmdResetQueryPool(cmd,directCoreState.asyncQueries905,0,interopContext.queryCount);
 if(smx_npu_enabled999()){VkQueryPoolCreateInfo q={VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};q.queryType=VK_QUERY_TYPE_TIMESTAMP;q.queryCount=npuMode999==3?8:4;CHECK(vkCreateQueryPool(device,&q,NULL,&npuPhase999[directCoreIndex]));vkCmdResetQueryPool(cmd,npuPhase999[directCoreIndex],0,q.queryCount);vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,npuPhase999[directCoreIndex],0);}

 // The same queue shares model intermediates. Explicit inter-job RAW/WAR/WAW dependency.
 if(getenv("SMX_PIPELINE905")){VkMemoryBarrier job={VK_STRUCTURE_TYPE_MEMORY_BARRIER};job.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT|VK_ACCESS_SHADER_READ_BIT;job.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&job,0,NULL,0,NULL);}

 VkMemoryBarrier mb={VK_STRUCTURE_TYPE_MEMORY_BARRIER};
 Dependency395 dep395={0};int useDependency395=getenv("SMX_DEPENDENCY_BARRIERS")&&!getenv("SMX_STRICT_BARRIERS");
 for(uint32_t i=0;i<directCoreState.nn;i++){


  if(npuMode999==3){
   if((i>=2&&i<=17)||(i>=161&&i<=182)||(i>=283&&i<=298))continue;
   if(i==18||i==183||i==299){unsigned cut=i==18?0:i==183?1:2;VkMemoryBarrier host={VK_STRUCTURE_TYPE_MEMORY_BARRIER};host.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,NULL,0,NULL);vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,npuPhase999[directCoreIndex],cut*2+1);CHECK(vkEndCommandBuffer(cmd));npuSegments1000[directCoreIndex][cut]=cmd;
    CHECK(vkAllocateCommandBuffers(device,&ca,&cmd));CHECK(vkBeginCommandBuffer(cmd,&begin));vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,npuPhase999[directCoreIndex],cut*2+2);host.srcAccessMask=VK_ACCESS_HOST_WRITE_BIT|VK_ACCESS_SHADER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_HOST_BIT|VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&host,0,NULL,0,NULL);npuSegments1000[directCoreIndex][cut+1]=cmd;
   }
  }else if(smx_npu_enabled999()){
   if(i>=(unsigned)(npuMode999==1?296:283)&&i<299)continue;
   if(i==299){VkMemoryBarrier host={VK_STRUCTURE_TYPE_MEMORY_BARRIER};host.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,NULL,0,NULL);vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,npuPhase999[directCoreIndex],1);CHECK(vkEndCommandBuffer(cmd));npuPrefix999[directCoreIndex]=cmd;CHECK(vkAllocateCommandBuffers(device,&ca,&cmd));CHECK(vkBeginCommandBuffer(cmd,&begin));vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,npuPhase999[directCoreIndex],2);host.srcAccessMask=VK_ACCESS_HOST_WRITE_BIT|VK_ACCESS_SHADER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_HOST_BIT|VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&host,0,NULL,0,NULL);npuPost999[directCoreIndex]=cmd;}
  }
  GraphNode*n=&directCoreState.nodes[i];int merge842=-1;if(fusion842&&(variant839==0||ab860)&&i+1<directCoreState.nn)for(unsigned j=0;j<40;j++)if(!strcmp(n->name,fusionSpecs842[j].first)&&!strcmp(directCoreState.nodes[i+1].name,fusionSpecs842[j].last)){merge842=(int)j;break;}
  if(useDependency395)dependency395(cmd,&dep395,n,&directCoreState.pipelines[n->pipeline],directCoreState.graphBuffers);
  else if(i&&!independent(&directCoreState.nodes[i-1],n)){mb.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;mb.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&mb,0,NULL,0,NULL);}
  if(directCoreState.fine||i==0)vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,directCoreState.asyncQueries905,directCoreState.fine?i*2:0);
  int first=!strcmp(n->name,"downscale-first"),last=!strcmp(n->name,"warp");
  VkPipeline p=merge842>=0?directCoreState.fused842[merge842]:first?directCoreState.first:last?directCoreState.last:directCoreState.pipelines[n->pipeline].pipeline;
  if(last&&exp860&&(!ab860||variant839==0))p=directCoreState.expWarp860;
  vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,p);
  if(i==0||(smx_npu_enabled999()&&(i==299||(npuMode999==3&&(i==18||i==183))))||directCoreState.nodes[i-1].set!=n->set)vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,directCoreState.layout,0,1,&n->set,0,NULL);
  if(first||last)vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,directCoreState.layout,1,1,&set,0,NULL);
  uint32_t nativeCfg830[16];memcpy(nativeCfg830,n->cfg,64);if(first||last){nativeCfg830[0]=interopContext.width;nativeCfg830[1]=interopContext.height;if(last&&getenv("SMX_REPROJECT_4X1093")){nativeCfg830[14]=0x534d5834u;nativeCfg830[15]=0x3e800000u;}}
  vkCmdPushConstants(cmd,directCoreState.layout,VK_SHADER_STAGE_COMPUTE_BIT,0,64,nativeCfg830);vkCmdDispatch(cmd,last?(interopContext.width*interopContext.height+255)/256:n->dispatch[0],n->dispatch[1],n->dispatch[2]);
  if(getenv("SMX_BLOCK851")){int e=phaseEnd851(i);if(e>=0)vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,directCoreState.asyncQueries905,e+1);}else if(directCoreState.fine||i+1==directCoreState.nn)vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,directCoreState.asyncQueries905,directCoreState.fine?i*2+1:1);
  if(smx_npu_enabled999()&&(i==299||(npuMode999==3&&(i==18||i==183))))vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,npuPhase999[directCoreIndex],npuMode999==3?7:3);
  if(merge842>=0){dep395.previous837=&directCoreState.nodes[++i];++merged842;}
 }
 fprintf(stderr,"FUSION842 variant=%u dispatches=%u fused_pairs=%u\n",variant839,directCoreState.nn-merged842,merged842);
 fprintf(stderr,"DIRECT DEPENDENCY837 enabled=%d calls=%u dependencies=%u proven_skips=%u\n",useDependency395,dep395.calls,dep395.dependencies,dep395.skipped837);CHECK(vkEndCommandBuffer(cmd));if(variant839==0){interopContext.core=smx_npu_enabled999()?(npuMode999==3?npuSegments1000[directCoreIndex][0]:npuPrefix999[directCoreIndex]):cmd;interopContext.alternates[directCoreIndex]=interopContext.core;}else directCoreState.baseline839=cmd;
  }forceBarriers839=0;
 if(getenv("SMX_REPROJECT_4X1093")||getenv("SMX_NATIVE_PROOF1100")||getenv("SMX_XMX_MULTI_NATIVE")){
  if(smx_npu_enabled999()||directCoreState.fine||getenv("SMX_AB_BARRIERS839")||getenv("SMX_AB_FUSION842")||getenv("SMX_AB_WARP860")){fprintf(stderr,"WARP_REUSE1093 unsupported graph mode; stop\n");exit(3);}
  GraphNode*last1093=NULL;for(unsigned i=0;i<directCoreState.nn;i++)if(!strcmp(directCoreState.nodes[i].name,"warp"))last1093=&directCoreState.nodes[i];
  if(!last1093){fprintf(stderr,"WARP_REUSE1093 missing warp node\n");exit(3);}
  if(getenv("SMX_NATIVE_PROOF1100"))directCoreState.reference1100=external_pipeline("shaders/native-reference1100.spv",&directCoreState.referenceModule1100,16);
  for(unsigned phase1093=2;phase1093<=(getenv("SMX_XMX_MULTI_NATIVE")?5u:getenv("SMX_NATIVE_PROOF1100")?4u:3u);phase1093++){if(phase1093==4&&!getenv("SMX_NATIVE_PROOF1100"))continue;
   VkCommandBufferAllocateInfo ca1093={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca1093.commandPool=directCoreState.pool;ca1093.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ca1093.commandBufferCount=1;
   VkCommandBuffer cmd1093;CHECK(vkAllocateCommandBuffers(device,&ca1093,&cmd1093));VkCommandBufferBeginInfo begin1093={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};CHECK(vkBeginCommandBuffer(cmd1093,&begin1093));
   vkCmdResetQueryPool(cmd1093,directCoreState.asyncQueries905,0,interopContext.queryCount);
   VkMemoryBarrier mb1093={VK_STRUCTURE_TYPE_MEMORY_BARRIER};mb1093.srcAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;mb1093.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
   vkCmdPipelineBarrier(cmd1093,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&mb1093,0,NULL,0,NULL);
   vkCmdWriteTimestamp(cmd1093,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,directCoreState.asyncQueries905,0);
   vkCmdBindPipeline(cmd1093,VK_PIPELINE_BIND_POINT_COMPUTE,phase1093==4?directCoreState.reference1100:directCoreState.last);
   vkCmdBindDescriptorSets(cmd1093,VK_PIPELINE_BIND_POINT_COMPUTE,directCoreState.layout,0,1,&last1093->set,0,NULL);
   vkCmdBindDescriptorSets(cmd1093,VK_PIPELINE_BIND_POINT_COMPUTE,directCoreState.layout,1,1,&directCoreState.imageSet,0,NULL);
   uint32_t cfg1093[16];memcpy(cfg1093,last1093->cfg,64);cfg1093[0]=interopContext.width;cfg1093[1]=interopContext.height;if(phase1093!=4){cfg1093[14]=0x534d5834u;cfg1093[15]=phase1093==5?0x3e800000u:phase1093==2?0x3f000000u:0x3f400000u;}
   vkCmdPushConstants(cmd1093,directCoreState.layout,VK_SHADER_STAGE_COMPUTE_BIT,0,64,cfg1093);
   vkCmdDispatch(cmd1093,(interopContext.width*interopContext.height+255)/256,1,1);
   for(unsigned q1093=1;q1093<interopContext.queryCount;q1093++)vkCmdWriteTimestamp(cmd1093,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,directCoreState.asyncQueries905,q1093);
   CHECK(vkEndCommandBuffer(cmd1093));directCoreState.warp1093[phase1093-2]=cmd1093;
  }
  fprintf(stderr,"WARP_REUSE1093 slot=%u neural_calls_per_pair=1 extra_warp_calls=2 quarter_approximation=1 new_nn_weights=0 original_input_snapshots=retained dependencies=retained\n",directCoreIndex);
 }
 ++directCoreIndex;return 0;
}
static void cleanup_external(void){npuDrop999();for(directCoreIndex=0;directCoreIndex<2;directCoreIndex++){
 if(!directCoreState.pool)continue;
 for(unsigned j=0;j<40;j++){if(directCoreState.fused842[j])vkDestroyPipeline(device,directCoreState.fused842[j],NULL);if(directCoreState.fusedModules842[j])vkDestroyShaderModule(device,directCoreState.fusedModules842[j],NULL);}
 if(directCoreState.reference1100)vkDestroyPipeline(device,directCoreState.reference1100,NULL);if(directCoreState.referenceModule1100)vkDestroyShaderModule(device,directCoreState.referenceModule1100,NULL);
 if(directCoreState.expWarp860)vkDestroyPipeline(device,directCoreState.expWarp860,NULL);if(directCoreState.expModule860)vkDestroyShaderModule(device,directCoreState.expModule860,NULL);
 if(directCoreState.asyncQueries905&&directCoreState.asyncQueries905!=interopContext.queries)vkDestroyQueryPool(device,directCoreState.asyncQueries905,NULL);
 vkDestroyCommandPool(device,directCoreState.pool,NULL);vkDestroyPipeline(device,directCoreState.first,NULL);vkDestroyPipeline(device,directCoreState.last,NULL);
 vkDestroyShaderModule(device,directCoreState.firstModule,NULL);vkDestroyShaderModule(device,directCoreState.lastModule,NULL);
 vkDestroySampler(device,directCoreState.sampler,NULL);vkDestroyDescriptorPool(device,directCoreState.descriptors,NULL);vkDestroyPipelineLayout(device,directCoreState.layout,NULL);vkDestroyDescriptorSetLayout(device,directCoreState.images,NULL);
 memset(&directCoreState,0,sizeof(directCoreState));
}}

int smx_graph_update_images(unsigned index,const VkImageView*views){
 if(index>=directCoreIndex||!directCoreStates[index].imageSet)return -1;
 ExternalCoreState*d=&directCoreStates[index];VkDescriptorImageInfo ii[3]={0};VkWriteDescriptorSet writes[3]={0};
 for(unsigned i=0;i<3;i++){ii[i].imageView=views[i];if(i<2)ii[i].sampler=d->sampler;ii[i].imageLayout=VK_IMAGE_LAYOUT_GENERAL;
 writes[i].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;writes[i].dstSet=d->imageSet;writes[i].dstBinding=i;writes[i].descriptorCount=1;
 writes[i].descriptorType=i<2?VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;writes[i].pImageInfo=&ii[i];}
 vkUpdateDescriptorSets(device,3,writes,0,NULL);return 0;
}

VkCommandBuffer smx_graph_core839(unsigned index,unsigned baseline){if(index>=directCoreIndex)return VK_NULL_HANDLE;return baseline&&directCoreStates[index].baseline839?directCoreStates[index].baseline839:interopContext.alternates[index];}

VkQueryPool smx_graph_queries905(unsigned i){return i<directCoreIndex?directCoreStates[i].asyncQueries905:VK_NULL_HANDLE;}

VkCommandBuffer smx_graph_warp1093(unsigned slot,unsigned phase){if(slot>=directCoreIndex||phase<2||phase>5||!directCoreStates[slot].warp1093[phase-2]){fprintf(stderr,"WARP_REUSE1093 missing phase command\n");exit(3);}return directCoreStates[slot].warp1093[phase-2];}
