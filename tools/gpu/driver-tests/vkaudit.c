/* vkaudit.c: checks for driver bugs found by the source audit of 29 Dec 2026, one test per process; build: python3 vkaudit-shaders.py, then gcc -I. -IMESA/include vkaudit.c -ldl -lpthread
 * vkaudit offset|nullubo|nullia|wait|cache|minmax|oom|badcache|queues|cwe */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/wait.h>
#include <vulkan/vulkan_core.h>
#include "spv.h"
static PFN_vkGetInstanceProcAddr gipa; static VkInstance I; static VkDevice D; static VkPhysicalDevice P; static VkQueue Q[2]; static VkCommandPool CP;
#define F(n) ((PFN_##n)gipa(I,#n))
#define OK(x) do{VkResult r_=(x); if(r_){printf("%s:%d failed %d\n",#x,__LINE__,r_);exit(2);}}while(0)
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static VkBuffer mkbuf(VkDeviceSize s,VkBufferUsageFlags u,void **map,VkDeviceMemory *mo){
  VkBuffer b;VkDeviceMemory m;VkMemoryRequirements r;
  OK(F(vkCreateBuffer)(D,&(VkBufferCreateInfo){.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=s,.usage=u},0,&b));
  F(vkGetBufferMemoryRequirements)(D,b,&r);
  OK(F(vkAllocateMemory)(D,&(VkMemoryAllocateInfo){.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=r.size},0,&m));
  OK(F(vkBindBufferMemory)(D,b,m,0)); if(map)OK(F(vkMapMemory)(D,m,0,VK_WHOLE_SIZE,0,map)); if(mo)*mo=m; return b;}
static VkCommandBuffer cb(void){VkCommandBuffer c;OK(F(vkAllocateCommandBuffers)(D,&(VkCommandBufferAllocateInfo){.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=CP,.commandBufferCount=1},&c));
  OK(F(vkBeginCommandBuffer)(c,&(VkCommandBufferBeginInfo){.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}));return c;}
static void run(VkCommandBuffer c){OK(F(vkEndCommandBuffer)(c));OK(F(vkQueueSubmit)(Q[0],1,&(VkSubmitInfo){.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&c},0));OK(F(vkQueueWaitIdle)(Q[0]));}
static VkShaderModule sm(const unsigned *c,size_t n){VkShaderModule m;OK(F(vkCreateShaderModule)(D,&(VkShaderModuleCreateInfo){.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=n,.pCode=c},0,&m));return m;}

static int t_offset(void){
  enum{W=64,H=64,OFF=16384}; uint64_t mod=0; VkImage im; VkMemoryRequirements r; VkDeviceMemory m; uint32_t *p,*o; int bad=0;
  VkSubresourceLayout pl={.offset=OFF,.rowPitch=W*4};
  VkImageDrmFormatModifierExplicitCreateInfoEXT ex={.sType=VK_STRUCTURE_TYPE_IMAGE_DRM_FORMAT_MODIFIER_EXPLICIT_CREATE_INFO_EXT,.drmFormatModifier=mod,.drmFormatModifierPlaneCount=1,.pPlaneLayouts=&pl};
  VkExternalMemoryImageCreateInfo ei={.sType=VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,.pNext=&ex,.handleTypes=VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT};
  OK(F(vkCreateImage)(D,&(VkImageCreateInfo){.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.pNext=&ei,.imageType=VK_IMAGE_TYPE_2D,.format=VK_FORMAT_R8G8B8A8_UNORM,.extent={W,H,1},.mipLevels=1,.arrayLayers=1,.samples=1,.tiling=VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT},0,&im));
  F(vkGetImageMemoryRequirements)(D,im,&r);
  OK(F(vkAllocateMemory)(D,&(VkMemoryAllocateInfo){.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=r.size+4*OFF},0,&m)); OK(F(vkBindImageMemory)(D,im,m,0)); OK(F(vkMapMemory)(D,m,0,VK_WHOLE_SIZE,0,(void**)&p));
  for(unsigned i=0;i<(r.size+4*OFF)/4;i++)p[i]=i;
  VkSubresourceLayout q; F(vkGetImageSubresourceLayout)(D,im,&(VkImageSubresource){.aspectMask=VK_IMAGE_ASPECT_MEMORY_PLANE_0_BIT_EXT},&q);
  VkBuffer b=mkbuf(W*H*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,(void**)&o,0); VkCommandBuffer c=cb();
  F(vkCmdCopyImageToBuffer)(c,im,VK_IMAGE_LAYOUT_GENERAL,b,1,&(VkBufferImageCopy){.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={W,H,1}}); run(c);
  for(int i=0;i<W*H;i++)bad+=o[i]!=OFF/4+i;
  printf("offset: reported %llu (want %d), wrong pixels %d of %d, first %u (want %u)\n",(unsigned long long)q.offset,OFF,bad,W*H,o[0],OFF/4); return bad||q.offset!=OFF;}

static VkPipeline cpipe(const unsigned *c,size_t n,VkDescriptorSetLayout *dl,int ndl,VkPipelineLayout *l){
  VkPipeline p; OK(F(vkCreatePipelineLayout)(D,&(VkPipelineLayoutCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=ndl,.pSetLayouts=dl,.pushConstantRangeCount=1,.pPushConstantRanges=&(VkPushConstantRange){VK_SHADER_STAGE_COMPUTE_BIT,0,16}},0,l));
  OK(F(vkCreateComputePipelines)(D,0,1,&(VkComputePipelineCreateInfo){.sType=VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,.stage={.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=sm(c,n),.pName="main"},.layout=*l},0,&p)); return p;}
static VkDescriptorSetLayout dsl(VkDescriptorType a,VkDescriptorType b,VkShaderStageFlags s){VkDescriptorSetLayout l;OK(F(vkCreateDescriptorSetLayout)(D,&(VkDescriptorSetLayoutCreateInfo){.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,.bindingCount=2,.pBindings=(VkDescriptorSetLayoutBinding[]){{0,a,1,s},{1,b,1,s}}},0,&l));return l;}
static VkDescriptorSet dset(VkDescriptorSetLayout l){VkDescriptorPool p;VkDescriptorSet s;
  OK(F(vkCreateDescriptorPool)(D,&(VkDescriptorPoolCreateInfo){.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,.maxSets=1,.poolSizeCount=3,.pPoolSizes=(VkDescriptorPoolSize[]){{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,2},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,2},{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,2}}},0,&p));
  OK(F(vkAllocateDescriptorSets)(D,&(VkDescriptorSetAllocateInfo){.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,.descriptorPool=p,.descriptorSetCount=1,.pSetLayouts=&l},&s));return s;}
static void wr(VkDescriptorSet s,int b,VkDescriptorType t,VkBuffer buf){F(vkUpdateDescriptorSets)(D,1,&(VkWriteDescriptorSet){.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=s,.dstBinding=b,.descriptorCount=1,.descriptorType=t,.pBufferInfo=&(VkDescriptorBufferInfo){buf,0,VK_WHOLE_SIZE},.pImageInfo=&(VkDescriptorImageInfo){0,0,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}},0,0);}
#define UB VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
#define SB VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
/* reads 1024 vec4 at a dynamic index from binding 0; a full buffer of 0x55 lies behind the zero page */
static int t_nullubo(void){int bad=0,badreal=0; uint32_t *o,*u; VkDeviceMemory m[8]; void *mp;
  for(int i=0;i<8;i++){mkbuf(1<<20,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,&mp,&m[i]);memset(mp,0x55,1<<20);}
  VkDescriptorSetLayout l=dsl(UB,SB,VK_SHADER_STAGE_COMPUTE_BIT); VkPipelineLayout pl; VkPipeline p=cpipe(ubo_spv,sizeof ubo_spv,&l,1,&pl);
  VkBuffer ob=mkbuf(16384,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,(void**)&o,0),rb=mkbuf(16384,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,(void**)&u,0); for(int i=0;i<4096;i++)u[i]=i+7;
  VkDescriptorSet s=dset(l); wr(s,1,SB,ob);
  for(int real=0;real<2;real++){wr(s,0,UB,real?rb:0);
   for(unsigned base=0;base<(real?1u:(8u<<20)/16);base+=1024*(base<8192?1:32)){memset(o,0xee,16384);VkCommandBuffer c=cb();F(vkCmdBindPipeline)(c,VK_PIPELINE_BIND_POINT_COMPUTE,p);F(vkCmdBindDescriptorSets)(c,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&s,0,0);F(vkCmdPushConstants)(c,pl,VK_SHADER_STAGE_COMPUTE_BIT,0,4,&base);F(vkCmdDispatch)(c,16,1,1);run(c);
    for(int i=0;i<4096;i++)if(real)badreal+=o[i]!=u[i];else bad+=o[i]!=0;}}
  printf("nullubo: %d nonzero dwords from the null buffer, %d wrong from a real one\n",bad,badreal);return bad||badreal;}
static int t_nullia(void){VkDescriptorSetLayout l=dsl(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,VK_SHADER_STAGE_FRAGMENT_BIT);wr(dset(l),0,VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,0);puts("nullia: no crash");return 0;}
/* queue 0: long job, signals S; queue 1: empty submit waiting for S at BOTTOM_OF_PIPE; its fence must not come first */
static int t_wait(void){int early=0;double lead=0;VkBuffer ob=mkbuf(16384,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,0,0);VkDescriptorSetLayout l=dsl(SB,SB,VK_SHADER_STAGE_COMPUTE_BIT);VkPipelineLayout pl;VkPipeline p=cpipe(busy_spv,sizeof busy_spv,&l,1,&pl);VkDescriptorSet s=dset(l);wr(s,0,SB,ob);wr(s,1,SB,ob);
  VkFence f[2];VkSemaphore se;for(int i=0;i<2;i++)OK(F(vkCreateFence)(D,&(VkFenceCreateInfo){.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO},0,&f[i]));OK(F(vkCreateSemaphore)(D,&(VkSemaphoreCreateInfo){.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO},0,&se));
  for(int n=0;n<10;n++){VkCommandBuffer c=cb();F(vkCmdBindPipeline)(c,VK_PIPELINE_BIND_POINT_COMPUTE,p);F(vkCmdBindDescriptorSets)(c,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&s,0,0);F(vkCmdDispatch)(c,64,64,1);OK(F(vkEndCommandBuffer)(c));
   OK(F(vkQueueSubmit)(Q[0],1,&(VkSubmitInfo){.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&c,.signalSemaphoreCount=1,.pSignalSemaphores=&se},f[0]));
   VkPipelineStageFlags st=VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;OK(F(vkQueueSubmit)(Q[1],1,&(VkSubmitInfo){.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=1,.pWaitSemaphores=&se,.pWaitDstStageMask=&st},f[1]));
   OK(F(vkWaitForFences)(D,1,&f[1],1,5000000000ull));double t=now();if(F(vkGetFenceStatus)(D,f[0])==VK_NOT_READY){early++;OK(F(vkWaitForFences)(D,1,&f[0],1,5000000000ull));lead+=now()-t;}
   OK(F(vkResetFences)(D,2,f));}
  printf("wait: %d of 10 waiting submits finished before the job they wait for (by %.1f ms on average)\n",early,early?lead/early:0);return early!=0;}
static const VkAllocationCallbacks *GA;static VkResult gres;static int cwe;
static VkPipeline gpipe(VkPipelineLayout l,VkShaderModule v,VkShaderModule f,VkPipelineCache pc){VkFormat fm=VK_FORMAT_R8G8B8A8_UNORM;VkPipeline p=0;
  VkPipelineRenderingCreateInfo ri={.sType=VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,.colorAttachmentCount=1,.pColorAttachmentFormats=&fm};
  gres=(F(vkCreateGraphicsPipelines)(D,pc,1,&(VkGraphicsPipelineCreateInfo){.sType=VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,.pNext=&ri,.stageCount=2,.pStages=(VkPipelineShaderStageCreateInfo[]){{.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=v,.pName="main"},{.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=f,.pName="main"}},
   .pVertexInputState=&(VkPipelineVertexInputStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO},.pInputAssemblyState=&(VkPipelineInputAssemblyStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST},
   .pViewportState=&(VkPipelineViewportStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,.viewportCount=1,.pViewports=&(VkViewport){0,0,512,512,0,1},.scissorCount=1,.pScissors=&(VkRect2D){{0,0},{512,512}}},.pRasterizationState=&(VkPipelineRasterizationStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,.lineWidth=1},
   .pMultisampleState=&(VkPipelineMultisampleStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=1},.pColorBlendState=&(VkPipelineColorBlendStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,.attachmentCount=1,.pAttachments=&(VkPipelineColorBlendAttachmentState){.colorWriteMask=15,.blendEnable=cwe,.srcColorBlendFactor=VK_BLEND_FACTOR_SRC_ALPHA,.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE,.dstAlphaBlendFactor=VK_BLEND_FACTOR_ZERO}},.pDynamicState=&(VkPipelineDynamicStateCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,.dynamicStateCount=cwe==2,.pDynamicStates=&(VkDynamicState){VK_DYNAMIC_STATE_COLOR_WRITE_ENABLE_EXT}},.layout=l},GA,&p));if(gres&&!GA)printf("pipeline failed %d\n",gres);return p;}
static VkPipelineLayout elayout(void){VkPipelineLayout l;OK(F(vkCreatePipelineLayout)(D,&(VkPipelineLayoutCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.pushConstantRangeCount=1,.pPushConstantRanges=&(VkPushConstantRange){VK_SHADER_STAGE_FRAGMENT_BIT,0,16}},0,&l));return l;}
static int t_cache(void){VkPipelineLayout l=elayout();VkShaderModule v=sm(vs_spv,sizeof vs_spv),f=sm(big_spv,sizeof big_spv);double t[8];for(int i=0;i<4;i++){t[i]=now();gpipe(l,v,f,0);t[i]=now()-t[i];}
  VkPipelineCache pc;OK(F(vkCreatePipelineCache)(D,&(VkPipelineCacheCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO},0,&pc));for(int i=4;i<8;i++){t[i]=now();VkPipeline p=gpipe(l,v,f,pc);F(vkDestroyPipeline)(D,p,0);t[i]=now()-t[i];}F(vkDestroyPipelineCache)(D,pc,0);
  printf("cache: same pipeline 4 times without VkPipelineCache %.1f %.1f %.1f %.1f ms; with one %.1f %.1f %.1f %.1f ms\n",t[0],t[1],t[2],t[3],t[4],t[5],t[6],t[7]);return t[2]>t[0]/2;}
static int t_minmax(void){uint32_t *o;VkDescriptorSetLayout l=dsl(SB,SB,VK_SHADER_STAGE_COMPUTE_BIT);VkPipelineLayout pl;double t=now();VkPipeline p=cpipe(mm_spv,sizeof mm_spv,&l,1,&pl);t=now()-t;(void)p;(void)o;printf("minmax: compiled in %.0f ms\n",t);return 0;}
static VkPipelineLayout ulayout(void){VkDescriptorSetLayout d=dsl(UB,UB,VK_SHADER_STAGE_FRAGMENT_BIT);VkPipelineLayout l;OK(F(vkCreatePipelineLayout)(D,&(VkPipelineLayoutCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=1,.pSetLayouts=&d},0,&l));return l;}
static int left;static void *VKAPI_PTR al(void*u,size_t n,size_t a,VkSystemAllocationScope s){return left--==0?0:aligned_alloc(a<16?16:a,(n+63)&~63ul);}
static void *VKAPI_PTR re(void*u,void*o,size_t n,size_t a,VkSystemAllocationScope s){return realloc(o,n);}static void VKAPI_PTR fr(void*u,void*p){free(p);}
/* every allocation of a pipeline creation fails once, with a cold and a warm cache */
static int t_oom(void){VkPipelineLayout l=ulayout();VkShaderModule v=sm(vs_spv,sizeof vs_spv),f=sm(smf_spv,sizeof smf_spv);int bad=0,n[2]={0};static const VkAllocationCallbacks ac={.pfnAllocation=al,.pfnReallocation=re,.pfnFree=fr};fflush(stdout);
  for(int warm=0;warm<2;warm++)for(int k=0;k<200;k++){int st,pi[2];pipe(pi);if(!fork()){VkPipelineCache pc;OK(F(vkCreatePipelineCache)(D,&(VkPipelineCacheCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO},0,&pc));if(warm)gpipe(l,v,f,pc);GA=&ac;left=k;VkPipeline p=gpipe(l,v,f,pc);if(p)F(vkDestroyPipeline)(D,p,GA);_exit(p?77:0);}
    wait(&st);if(WIFEXITED(st)&&WEXITSTATUS(st)==77)break;n[warm]++;if(st)bad++;}
  printf("oom: %d + %d failing allocations (cold, warm cache), %d crashes\n",n[0],n[1],bad);return bad!=0;}
/* each 8th byte of the pipeline cache data is damaged once */
static int t_badcache(void){VkPipelineLayout l=ulayout();VkShaderModule v=sm(vs_spv,sizeof vs_spv),f=sm(smf_spv,sizeof smf_spv);VkPipelineCache pc;size_t n=0;OK(F(vkCreatePipelineCache)(D,&(VkPipelineCacheCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO},0,&pc));gpipe(l,v,f,pc);
  OK(F(vkGetPipelineCacheData)(D,pc,&n,0));unsigned char*b=malloc(n);OK(F(vkGetPipelineCacheData)(D,pc,&n,b));int bad=0,t=0;fflush(stdout);
  for(size_t i=32;i<n;i+=getenv("STEP")?atoi(getenv("STEP")):8,t++){int st;if(!fork()){b[i]^=0xff;alarm(5);VkPipelineCache c2;if(F(vkCreatePipelineCache)(D,&(VkPipelineCacheCreateInfo){.sType=VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,.initialDataSize=n,.pInitialData=b},0,&c2))_exit(0);VkPipeline p=gpipe(l,v,f,c2);if(p)F(vkDestroyPipeline)(D,p,0);_exit(0);}
    wait(&st);if(st){bad++;if(getenv("SHOW"))printf("crash at %zu of %zu (st %x)\n",i,n,st);fflush(stdout);}}
  printf("badcache: %zu bytes, %d damaged copies, %d crashes\n",n,t,bad);return bad!=0;}
/* two threads render the same size on their own queue at the same time; every pixel is checked */
static VkPipeline qp;static VkPipelineLayout ql;static int qbad[2],qres;static pthread_mutex_t qm=PTHREAD_MUTEX_INITIALIZER;
static void *qwork(void *arg){int q=(int)(long)arg;enum{S=512};VkCommandPool cp;VkCommandBuffer c;VkImage im;VkImageView iv;VkMemoryRequirements r;VkDeviceMemory m;uint32_t*o;VkFence f;VkBuffer b=mkbuf(S*S*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,(void**)&o,0);
  OK(F(vkCreateImage)(D,&(VkImageCreateInfo){.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,.format=VK_FORMAT_R8G8B8A8_UNORM,.extent={S,S,1},.mipLevels=1,.arrayLayers=1,.samples=1,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT},0,&im));F(vkGetImageMemoryRequirements)(D,im,&r);
  OK(F(vkAllocateMemory)(D,&(VkMemoryAllocateInfo){.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=r.size},0,&m));OK(F(vkBindImageMemory)(D,im,m,0));VkImageSubresourceRange sr={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
  OK(F(vkCreateImageView)(D,&(VkImageViewCreateInfo){.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=im,.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=VK_FORMAT_R8G8B8A8_UNORM,.subresourceRange=sr},0,&iv));OK(F(vkCreateFence)(D,&(VkFenceCreateInfo){.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO},0,&f));
  OK(F(vkCreateCommandPool)(D,&(VkCommandPoolCreateInfo){.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT},0,&cp));OK(F(vkAllocateCommandBuffers)(D,&(VkCommandBufferAllocateInfo){.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=cp,.commandBufferCount=1},&c));
  for(int n=0;n<400;n++){float a[4]={(n&255)/255.f,q,((n*7)&255)/255.f,1};uint32_t want=0xff000000u|(uint32_t)((n*7)&255)<<16|(q?0xff00:0)|(n&255);OK(F(vkBeginCommandBuffer)(c,&(VkCommandBufferBeginInfo){.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}));
   VkMemoryBarrier mb={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT,.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT};
   ((PFN_vkCmdBeginRenderingKHR)gipa(I,"vkCmdBeginRenderingKHR"))(c,&(VkRenderingInfo){.sType=VK_STRUCTURE_TYPE_RENDERING_INFO,.renderArea={{0,0},{S,S}},.layerCount=1,.colorAttachmentCount=1,.pColorAttachments=&(VkRenderingAttachmentInfo){.sType=VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,.imageView=iv,.imageLayout=VK_IMAGE_LAYOUT_GENERAL,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE}});
   F(vkCmdBindPipeline)(c,VK_PIPELINE_BIND_POINT_GRAPHICS,qp);F(vkCmdPushConstants)(c,ql,VK_SHADER_STAGE_FRAGMENT_BIT,0,16,a);F(vkCmdDraw)(c,64*64*6,1,0,0);((PFN_vkCmdEndRenderingKHR)gipa(I,"vkCmdEndRenderingKHR"))(c);
   F(vkCmdPipelineBarrier)(c,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,1,&mb,0,0,0,0);F(vkCmdCopyImageToBuffer)(c,im,VK_IMAGE_LAYOUT_GENERAL,b,1,&(VkBufferImageCopy){.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={S,S,1}});OK(F(vkEndCommandBuffer)(c));
   int oq=getenv("ONEQ")!=0;if(oq)pthread_mutex_lock(&qm);OK(F(vkQueueSubmit)(Q[oq?0:q],1,&(VkSubmitInfo){.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&c},f));if(oq)pthread_mutex_unlock(&qm);VkResult w=F(vkWaitForFences)(D,1,&f,1,8000000000ull);if(w){qres=w;return 0;}OK(F(vkResetFences)(D,1,&f));int e=0;for(int i=0;i<S*S;i++){if(o[i]!=want&&!e)printf("q%d frame %d first bad pixel %d,%d: %08x want %08x\n",q,n,i%S,i/S,o[i],want);e+=o[i]!=want;}if(e)printf("  %d bad pixels\n",e);qbad[q]+=e!=0;}
  return 0;}
static int t_queues(void){pthread_t t[2];ql=elayout();qp=gpipe(ql,sm(grid_spv,sizeof grid_spv),sm(pc_spv,sizeof pc_spv),0);double s=now();for(long i=0;i<2;i++)pthread_create(&t[i],0,qwork,(void*)i);for(int i=0;i<2;i++)pthread_join(t[i],0);
  printf("queues: wrong frames %d and %d of 400, result %d, %.1f s\n",qbad[0],qbad[1],qres,(now()-s)/1e3);return qbad[0]||qbad[1]||qres;}
/* blending with dynamic color write enable: run with PCO_DEBUG_PRINT=fs, there must be no f16sop (not on the GE8300, it hides the extension) */
static int t_cwe(void){VkPipelineLayout l=elayout();cwe=getenv("PLAIN")?1:2;gpipe(l,sm(vs_spv,sizeof vs_spv),sm(pc_spv,sizeof pc_spv),0);return gres;}
int main(int c,char**v){void*h=dlopen("libvulkan.so.1",RTLD_NOW);gipa=(void*)dlsym(h,"vkGetInstanceProcAddr");VkPhysicalDevice pd[4];uint32_t n=4;const char*t=v[1];
  OK(((PFN_vkCreateInstance)gipa(0,"vkCreateInstance"))(&(VkInstanceCreateInfo){.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&(VkApplicationInfo){.apiVersion=VK_API_VERSION_1_2}},0,&I));F(vkEnumeratePhysicalDevices)(I,&n,pd);P=pd[0];
  float pr[2]={1,1};VkPhysicalDeviceRobustness2FeaturesEXT rb={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT,.nullDescriptor=1};VkPhysicalDeviceDynamicRenderingFeatures dr={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES,.pNext=&rb,.dynamicRendering=1};
  const char*e[]={"VK_EXT_robustness2","VK_KHR_dynamic_rendering","VK_EXT_image_drm_format_modifier","VK_KHR_external_memory_fd","VK_EXT_external_memory_dma_buf","VK_EXT_color_write_enable"};VkPhysicalDeviceColorWriteEnableFeaturesEXT cf={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COLOR_WRITE_ENABLE_FEATURES_EXT,.colorWriteEnable=1};int cw=!strcmp(t,"cwe")&&!getenv("PLAIN");if(cw)rb.pNext=&cf;
  OK(F(vkCreateDevice)(P,&(VkDeviceCreateInfo){.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.pNext=&dr,.queueCreateInfoCount=1,.pQueueCreateInfos=&(VkDeviceQueueCreateInfo){.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueCount=2,.pQueuePriorities=pr},.enabledExtensionCount=5+cw,.ppEnabledExtensionNames=e},0,&D));
  for(int i=0;i<2;i++)F(vkGetDeviceQueue)(D,0,i,&Q[i]);OK(F(vkCreateCommandPool)(D,&(VkCommandPoolCreateInfo){.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO},0,&CP));
  int r=!strcmp(t,"offset")?t_offset():!strcmp(t,"nullubo")?t_nullubo():!strcmp(t,"nullia")?t_nullia():!strcmp(t,"wait")?t_wait():!strcmp(t,"cache")?t_cache():!strcmp(t,"queues")?t_queues():!strcmp(t,"cwe")?t_cwe():!strcmp(t,"oom")?t_oom():!strcmp(t,"badcache")?t_badcache():t_minmax();puts(r?"  FAIL":"  ok");return r;}
