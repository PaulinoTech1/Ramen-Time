#include "vk_game.h"
#include "gameplay/egg_scatter.h"
#include "game_spv.h"
#include "vk_pipeline_cache.h"
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_android.h>
#include <android/log.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace ramen {
namespace {
void check(VkResult r,const char* op) { if(r!=VK_SUCCESS) throw std::runtime_error(std::string(op)+" VkResult="+std::to_string(r)); }
uint32_t memoryType(const VkPhysicalDeviceMemoryProperties& m,uint32_t bits,VkMemoryPropertyFlags flags) {
 for(uint32_t i=0;i<m.memoryTypeCount;i++) if((bits&(1u<<i)) && (m.memoryTypes[i].propertyFlags&flags)==flags) return i;
 throw std::runtime_error("Vulkan memory type unavailable");
}
}
struct VkGame::Impl {
 static constexpr size_t maxVertices=262144, maxPackets=4096;
 struct Push { float cam[4]{}, projection[4]{}, options[4]{}; } push;
 struct Packet { uint32_t first,count,instanceFirst,instances,kind; Push push; };
 std::vector<LitVertex> vertices;
 std::vector<float> instances;
 std::vector<Packet> packets;
 ANativeWindow* window{}; VkInstance instance{}; VkPhysicalDevice physical{}; VkDevice device{}; VkSurfaceKHR surface{};
 VkPhysicalDeviceProperties props{}; VkPhysicalDeviceMemoryProperties memory{};
 uint32_t family{},timestampBits{},imageIndex{},targetW{},targetH{};
 VkQueue queue{}; VkSwapchainKHR chain{}; VkExtent2D extent{}; VkFormat surfaceFormat{};
 std::vector<VkImage> images; std::vector<VkSemaphore> ready;
 VkSemaphore acquired{}; VkFence fence{}; bool submitted{},recreate{},timing{};
 VkCommandPool pool{}; VkCommandBuffer command{}; VkQueryPool queries{};
 VkBuffer buffer{}; VkDeviceMemory bufferMemory{}; void* mapped{};
 static constexpr VkDeviceSize instanceOffset=maxVertices*sizeof(LitVertex);
 static constexpr VkDeviceSize bufferBytes=instanceOffset+(kDecorativeEggs+1)*3*sizeof(float);
 VkImage color{},depth{}; VkDeviceMemory colorMemory{},depthMemory{}; VkImageView colorView{},depthView{};
 VkRenderPass pass{}; VkFramebuffer framebuffer{}; VkPipelineLayout layout{}; VkPipeline pipelines[3]{}; VkPipelineCache pipelineCache{};
 static constexpr const char* kPipelineCachePath="/data/data/com.ramentime.game/cache/vk_game_pipeline.cache";
 VkFormat depthFormat{}; bool lazyDepth{}; VkFilter filter=VK_FILTER_NEAREST;
 PFN_vkGetPastPresentationTimingGOOGLE past{};
 unsigned frameCount{}; double gpuMs{-1}; uint32_t lastPresentID{}; uint64_t lastPresentNs{};
 std::array<double,120> intervals{}; size_t intervalCount{};
 std::vector<VkPastPresentationTimingGOOGLE> pastTimes;
 ~Impl() { release(); }
 void releaseTarget() {
  if(!device) return;
  if(framebuffer) vkDestroyFramebuffer(device,framebuffer,nullptr); framebuffer={};
  if(colorView) vkDestroyImageView(device,colorView,nullptr); colorView={};
  if(depthView) vkDestroyImageView(device,depthView,nullptr); depthView={};
  if(color) vkDestroyImage(device,color,nullptr); color={};
  if(depth) vkDestroyImage(device,depth,nullptr); depth={};
  if(colorMemory) vkFreeMemory(device,colorMemory,nullptr); colorMemory={};
  if(depthMemory) vkFreeMemory(device,depthMemory,nullptr); depthMemory={};
 }
 void release() {
  if(device) {
   vkDeviceWaitIdle(device);
   releaseTarget();
   for(auto pipeline:pipelines) if(pipeline) vkDestroyPipeline(device,pipeline,nullptr);
   if(layout) vkDestroyPipelineLayout(device,layout,nullptr);
   if(pass) vkDestroyRenderPass(device,pass,nullptr);
   if(mapped) vkUnmapMemory(device,bufferMemory);
   if(buffer) vkDestroyBuffer(device,buffer,nullptr);
   if(bufferMemory) vkFreeMemory(device,bufferMemory,nullptr);
   if(pool) vkDestroyCommandPool(device,pool,nullptr);
   if(queries) vkDestroyQueryPool(device,queries,nullptr);
   if(fence) vkDestroyFence(device,fence,nullptr);
   if(acquired) vkDestroySemaphore(device,acquired,nullptr);
   for(auto s:ready) vkDestroySemaphore(device,s,nullptr);
   if(chain) vkDestroySwapchainKHR(device,chain,nullptr);
   saveAndDestroyPipelineCache(device,pipelineCache,kPipelineCachePath);
   vkDestroyDevice(device,nullptr); device={};
  }
  if(surface) vkDestroySurfaceKHR(instance,surface,nullptr);
  if(instance) vkDestroyInstance(instance,nullptr);
  if(window) ANativeWindow_release(window);
  window=nullptr; surface={}; instance={};
 }
 void makeChain() {
  check(vkDeviceWaitIdle(device),"resize drain");
  VkSurfaceCapabilitiesKHR caps{}; check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical,surface,&caps),"surface caps");
  if(!(caps.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_DST_BIT)) throw std::runtime_error("Swapchain lacks transfer destination support");
  extent=caps.currentExtent;
  if(extent.width==UINT32_MAX) {
   int w=ANativeWindow_getWidth(window),h=ANativeWindow_getHeight(window);
   if(w<=0||h<=0) throw std::runtime_error("Surface has no extent");
   extent.width=std::clamp(uint32_t(w),caps.minImageExtent.width,caps.maxImageExtent.width);
   extent.height=std::clamp(uint32_t(h),caps.minImageExtent.height,caps.maxImageExtent.height);
  }
  if(extent.width==0||extent.height==0) throw std::runtime_error("Swapchain extent is zero");
  VkSwapchainCreateInfoKHR sc{}; sc.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR; sc.surface=surface;
  sc.minImageCount=std::max(2u,caps.minImageCount); if(caps.maxImageCount) sc.minImageCount=std::min(sc.minImageCount,caps.maxImageCount);
  sc.imageFormat=surfaceFormat; sc.imageColorSpace=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; sc.imageExtent=extent; sc.imageArrayLayers=1;
  sc.imageUsage=VK_IMAGE_USAGE_TRANSFER_DST_BIT; sc.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;
  sc.preTransform=(caps.supportedTransforms&VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)?VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR:caps.currentTransform;
  if(sc.preTransform!=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) throw std::runtime_error("Identity surface orientation unsupported");
  for(auto alpha:{VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR}) if(caps.supportedCompositeAlpha&alpha) { sc.compositeAlpha=alpha; break; }
  sc.presentMode=VK_PRESENT_MODE_FIFO_KHR; sc.clipped=VK_TRUE; sc.oldSwapchain=chain;
  VkSwapchainKHR next{}; check(vkCreateSwapchainKHR(device,&sc,nullptr,&next),"swapchain");
  for(auto s:ready) vkDestroySemaphore(device,s,nullptr); ready.clear();
  if(chain) vkDestroySwapchainKHR(device,chain,nullptr); chain=next;
  uint32_t n=0; check(vkGetSwapchainImagesKHR(device,chain,&n,nullptr),"swapchain image count"); images.resize(n); check(vkGetSwapchainImagesKHR(device,chain,&n,images.data()),"swapchain images");
  VkSemaphoreCreateInfo sem{}; sem.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  for(uint32_t i=0;i<n;i++) { VkSemaphore s{}; check(vkCreateSemaphore(device,&sem,nullptr,&s),"present semaphore"); ready.push_back(s); }
  lastPresentID=0; lastPresentNs=0; intervalCount=0; recreate=false;
 }
 void makeImage(VkFormat format,VkImageUsageFlags usage,VkImageAspectFlags aspect,VkImage& image,VkDeviceMemory& allocation,VkImageView& view,bool transient) {
  VkImageCreateInfo ii{}; ii.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType=VK_IMAGE_TYPE_2D; ii.format=format;
  ii.extent={targetW,targetH,1}; ii.mipLevels=1; ii.arrayLayers=1; ii.samples=VK_SAMPLE_COUNT_1_BIT; ii.tiling=VK_IMAGE_TILING_OPTIMAL; ii.usage=usage;
  check(vkCreateImage(device,&ii,nullptr,&image),"target image"); VkMemoryRequirements req{}; vkGetImageMemoryRequirements(device,image,&req);
  uint32_t type=memoryType(memory,req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  if(transient) for(uint32_t i=0;i<memory.memoryTypeCount;i++) if((req.memoryTypeBits&(1u<<i)) && (memory.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT)) { type=i; lazyDepth=true; break; }
  VkMemoryAllocateInfo a{}; a.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; a.allocationSize=req.size; a.memoryTypeIndex=type; check(vkAllocateMemory(device,&a,nullptr,&allocation),"target memory"); check(vkBindImageMemory(device,image,allocation,0),"bind target");
  VkImageViewCreateInfo vi{}; vi.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; vi.image=image; vi.viewType=VK_IMAGE_VIEW_TYPE_2D; vi.format=format; vi.subresourceRange={aspect,0,1,0,1}; check(vkCreateImageView(device,&vi,nullptr,&view),"target view");
 }
 void makeTarget(uint32_t w,uint32_t h) {
  check(vkDeviceWaitIdle(device),"target drain"); releaseTarget(); targetW=w; targetH=h; lazyDepth=false;
  makeImage(VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,VK_IMAGE_ASPECT_COLOR_BIT,color,colorMemory,colorView,false);
  makeImage(depthFormat,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,VK_IMAGE_ASPECT_DEPTH_BIT,depth,depthMemory,depthView,true);
  VkImageView attachments[]={colorView,depthView}; VkFramebufferCreateInfo fb{}; fb.sType=VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO; fb.renderPass=pass; fb.attachmentCount=2; fb.pAttachments=attachments; fb.width=w; fb.height=h; fb.layers=1; check(vkCreateFramebuffer(device,&fb,nullptr,&framebuffer),"framebuffer");
 }
 void makePipelines() {
  VkShaderModule modules[2]{};
  try {
   const uint32_t* codes[]={game_vert,game_frag}; const size_t sizes[]={sizeof(game_vert),sizeof(game_frag)};
   VkPipelineShaderStageCreateInfo stages[2]{};
   for(int i=0;i<2;i++) { VkShaderModuleCreateInfo s{}; s.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; s.codeSize=sizes[i]; s.pCode=codes[i]; check(vkCreateShaderModule(device,&s,nullptr,&modules[i]),"game shader"); stages[i].sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; stages[i].stage=i?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT; stages[i].module=modules[i]; stages[i].pName="main"; }
   VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(Push)}; VkPipelineLayoutCreateInfo lc{}; lc.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; lc.pushConstantRangeCount=1; lc.pPushConstantRanges=&range; check(vkCreatePipelineLayout(device,&lc,nullptr,&layout),"game layout");
   VkVertexInputBindingDescription bindings[]={{0,sizeof(LitVertex),VK_VERTEX_INPUT_RATE_VERTEX},{1,3*sizeof(float),VK_VERTEX_INPUT_RATE_INSTANCE}};
   VkVertexInputAttributeDescription attrs[]={{0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,3*sizeof(float)},{2,0,VK_FORMAT_R32G32B32_SFLOAT,6*sizeof(float)},{3,0,VK_FORMAT_R32_SFLOAT,9*sizeof(float)},{4,1,VK_FORMAT_R32G32B32_SFLOAT,0},{5,0,VK_FORMAT_R32G32_SFLOAT,10*sizeof(float)},{6,0,VK_FORMAT_R32G32B32_SFLOAT,12*sizeof(float)}};
   VkPipelineVertexInputStateCreateInfo vi{}; vi.sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO; vi.vertexBindingDescriptionCount=2; vi.pVertexBindingDescriptions=bindings; vi.vertexAttributeDescriptionCount=7; vi.pVertexAttributeDescriptions=attrs;
   VkPipelineInputAssemblyStateCreateInfo ia{}; ia.sType=VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
   VkPipelineViewportStateCreateInfo vp{}; vp.sType=VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO; vp.viewportCount=1; vp.scissorCount=1;
   VkPipelineRasterizationStateCreateInfo rs{}; rs.sType=VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO; rs.polygonMode=VK_POLYGON_MODE_FILL; rs.cullMode=VK_CULL_MODE_NONE; rs.lineWidth=1;
   VkPipelineMultisampleStateCreateInfo ms{}; ms.sType=VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO; ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
   VkPipelineDepthStencilStateCreateInfo ds{}; ds.sType=VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO; ds.depthTestEnable=VK_TRUE; ds.depthCompareOp=VK_COMPARE_OP_LESS;
   VkPipelineColorBlendAttachmentState blend{}; blend.colorWriteMask=15; blend.srcColorBlendFactor=VK_BLEND_FACTOR_SRC_ALPHA; blend.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; blend.colorBlendOp=VK_BLEND_OP_ADD; blend.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE; blend.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; blend.alphaBlendOp=VK_BLEND_OP_ADD;
   VkPipelineColorBlendStateCreateInfo cb{}; cb.sType=VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO; cb.attachmentCount=1; cb.pAttachments=&blend;
   const VkDynamicState states[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR}; VkPipelineDynamicStateCreateInfo dy{}; dy.sType=VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO; dy.dynamicStateCount=2; dy.pDynamicStates=states;
   if(!pipelineCache) pipelineCache=loadPipelineCache(device,kPipelineCachePath);
   for(int kind=0;kind<3;kind++) {
    ia.topology=kind==2?VK_PRIMITIVE_TOPOLOGY_LINE_LIST:VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; ds.depthWriteEnable=kind==0; blend.blendEnable=kind==1;
    VkGraphicsPipelineCreateInfo pc{}; pc.sType=VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO; pc.stageCount=2; pc.pStages=stages; pc.pVertexInputState=&vi; pc.pInputAssemblyState=&ia; pc.pViewportState=&vp; pc.pRasterizationState=&rs; pc.pMultisampleState=&ms; pc.pDepthStencilState=&ds; pc.pColorBlendState=&cb; pc.pDynamicState=&dy; pc.layout=layout; pc.renderPass=pass;
    check(vkCreateGraphicsPipelines(device,pipelineCache,1,&pc,nullptr,&pipelines[kind]),"game pipeline");
   }
   for(auto module:modules) vkDestroyShaderModule(device,module,nullptr);
  } catch(...) { for(auto m:modules) if(m) vkDestroyShaderModule(device,m,nullptr); throw; }
 }
 void initialize(ANativeWindow* w) {
  if(!w) throw std::runtime_error("ANativeWindow is null");
  window=w; ANativeWindow_acquire(window);
  VkApplicationInfo app{}; app.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO; app.apiVersion=VK_API_VERSION_1_1; app.pApplicationName="Ramen Time experimental Vulkan";
  const char* extensions[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_ANDROID_SURFACE_EXTENSION_NAME}; VkInstanceCreateInfo ic{}; ic.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; ic.pApplicationInfo=&app; ic.enabledExtensionCount=2; ic.ppEnabledExtensionNames=extensions; check(vkCreateInstance(&ic,nullptr,&instance),"game instance");
  VkAndroidSurfaceCreateInfoKHR sc{}; sc.sType=VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR; sc.window=window; check(vkCreateAndroidSurfaceKHR(instance,&sc,nullptr,&surface),"game surface");
  uint32_t n=0; check(vkEnumeratePhysicalDevices(instance,&n,nullptr),"device count"); if(!n) throw std::runtime_error("No Vulkan device"); std::vector<VkPhysicalDevice> ds(n); check(vkEnumeratePhysicalDevices(instance,&n,ds.data()),"devices"); physical=ds[0]; vkGetPhysicalDeviceProperties(physical,&props); vkGetPhysicalDeviceMemoryProperties(physical,&memory);
  uint32_t qn=0; vkGetPhysicalDeviceQueueFamilyProperties(physical,&qn,nullptr); std::vector<VkQueueFamilyProperties> qs(qn); vkGetPhysicalDeviceQueueFamilyProperties(physical,&qn,qs.data()); bool found=false;
  for(uint32_t i=0;i<qn;i++) { VkBool32 support{}; check(vkGetPhysicalDeviceSurfaceSupportKHR(physical,i,surface,&support),"surface queue"); if(support&&(qs[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)&&qs[i].timestampValidBits) { family=i; timestampBits=qs[i].timestampValidBits; found=true; break; } } if(!found) throw std::runtime_error("No graphics/present/timestamp queue");
  uint32_t en=0; check(vkEnumerateDeviceExtensionProperties(physical,nullptr,&en,nullptr),"extension count"); std::vector<VkExtensionProperties> es(en); check(vkEnumerateDeviceExtensionProperties(physical,nullptr,&en,es.data()),"extensions"); for(auto& e:es) if(std::strcmp(e.extensionName,VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME)==0) timing=true;
  std::vector<const char*> enabled{VK_KHR_SWAPCHAIN_EXTENSION_NAME}; if(timing) enabled.push_back(VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME);
  float priority=1; VkDeviceQueueCreateInfo qc{}; qc.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO; qc.queueFamilyIndex=family; qc.queueCount=1; qc.pQueuePriorities=&priority; VkDeviceCreateInfo dc{}; dc.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO; dc.queueCreateInfoCount=1; dc.pQueueCreateInfos=&qc; dc.enabledExtensionCount=static_cast<uint32_t>(enabled.size()); dc.ppEnabledExtensionNames=enabled.data(); check(vkCreateDevice(physical,&dc,nullptr,&device),"game device"); vkGetDeviceQueue(device,family,0,&queue);
  if(timing) { past=reinterpret_cast<PFN_vkGetPastPresentationTimingGOOGLE>(vkGetDeviceProcAddr(device,"vkGetPastPresentationTimingGOOGLE")); if(!past) throw std::runtime_error("Display timing entry point missing"); }
  uint32_t fn=0; check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&fn,nullptr),"format count"); std::vector<VkSurfaceFormatKHR> formats(fn); check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&fn,formats.data()),"formats");
  for(auto f:formats) if((f.format==VK_FORMAT_R8G8B8A8_UNORM||f.format==VK_FORMAT_B8G8R8A8_UNORM)&&f.colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { surfaceFormat=f.format; if(f.format==VK_FORMAT_R8G8B8A8_UNORM) break; } if(surfaceFormat==VK_FORMAT_UNDEFINED) throw std::runtime_error("No supported UNORM surface format");
  VkFormatProperties fp{}; vkGetPhysicalDeviceFormatProperties(physical,VK_FORMAT_R8G8B8A8_UNORM,&fp); if(!(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_SRC_BIT)) throw std::runtime_error("RGBA8 blit source unsupported"); filter=(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)?VK_FILTER_LINEAR:VK_FILTER_NEAREST;
  vkGetPhysicalDeviceFormatProperties(physical,surfaceFormat,&fp); if(!(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_DST_BIT)) throw std::runtime_error("Surface blit destination unsupported");
  for(auto f:{VK_FORMAT_D16_UNORM,VK_FORMAT_D32_SFLOAT}) { vkGetPhysicalDeviceFormatProperties(physical,f,&fp); if(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) { depthFormat=f; break; } } if(depthFormat==VK_FORMAT_UNDEFINED) throw std::runtime_error("No depth format");
  makeChain();
  VkAttachmentDescription attachments[2]{}; attachments[0].format=VK_FORMAT_R8G8B8A8_UNORM; attachments[0].samples=VK_SAMPLE_COUNT_1_BIT; attachments[0].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR; attachments[0].storeOp=VK_ATTACHMENT_STORE_OP_STORE; attachments[0].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE; attachments[0].stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE; attachments[0].initialLayout=VK_IMAGE_LAYOUT_UNDEFINED; attachments[0].finalLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
  attachments[1]=attachments[0]; attachments[1].format=depthFormat; attachments[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE; attachments[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  VkAttachmentReference colorRef{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},depthRef{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}; VkSubpassDescription sub{}; sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS; sub.colorAttachmentCount=1; sub.pColorAttachments=&colorRef; sub.pDepthStencilAttachment=&depthRef;
  VkSubpassDependency deps[2]{}; deps[0].srcSubpass=VK_SUBPASS_EXTERNAL; deps[0].dstSubpass=0; deps[0].srcStageMask=VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; deps[0].dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT; deps[0].dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  deps[1].srcSubpass=0; deps[1].dstSubpass=VK_SUBPASS_EXTERNAL; deps[1].srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; deps[1].dstStageMask=VK_PIPELINE_STAGE_TRANSFER_BIT; deps[1].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; deps[1].dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
  VkRenderPassCreateInfo rp{}; rp.sType=VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO; rp.attachmentCount=2; rp.pAttachments=attachments; rp.subpassCount=1; rp.pSubpasses=&sub; rp.dependencyCount=2; rp.pDependencies=deps; check(vkCreateRenderPass(device,&rp,nullptr,&pass),"game render pass"); makePipelines();
  VkBufferCreateInfo bc{}; bc.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bc.size=bufferBytes; bc.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT; check(vkCreateBuffer(device,&bc,nullptr,&buffer),"game vertices"); VkMemoryRequirements req{}; vkGetBufferMemoryRequirements(device,buffer,&req);
  VkMemoryAllocateInfo alloc{}; alloc.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; alloc.allocationSize=req.size; alloc.memoryTypeIndex=memoryType(memory,req.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); check(vkAllocateMemory(device,&alloc,nullptr,&bufferMemory),"vertex memory"); check(vkBindBufferMemory(device,buffer,bufferMemory,0),"bind vertices"); check(vkMapMemory(device,bufferMemory,0,VK_WHOLE_SIZE,0,&mapped),"map vertices");
  VkCommandPoolCreateInfo cp{}; cp.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; cp.queueFamilyIndex=family; cp.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; check(vkCreateCommandPool(device,&cp,nullptr,&pool),"game command pool"); VkCommandBufferAllocateInfo ca{}; ca.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO; ca.commandPool=pool; ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount=1; check(vkAllocateCommandBuffers(device,&ca,&command),"game command buffer");
  VkQueryPoolCreateInfo qp{}; qp.sType=VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO; qp.queryType=VK_QUERY_TYPE_TIMESTAMP; qp.queryCount=2; check(vkCreateQueryPool(device,&qp,nullptr,&queries),"game timestamps");
  VkSemaphoreCreateInfo sem{}; sem.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO; check(vkCreateSemaphore(device,&sem,nullptr,&acquired),"game acquire semaphore"); VkFenceCreateInfo fc{}; fc.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO; check(vkCreateFence(device,&fc,nullptr,&fence),"game fence");
  vertices.reserve(maxVertices); instances.reserve((kDecorativeEggs+1)*3); packets.reserve(maxPackets);
  __android_log_print(ANDROID_LOG_INFO,"RamenVk","initialized %s; api=%u driver=%u images=%zu timestamps=%u; experimental graphics only",props.deviceName,props.apiVersion,props.driverVersion,images.size(),timestampBits);
 }
 void add(uint32_t first,uint32_t count,uint32_t mode,uint32_t kind=0,uint32_t instanceFirst=0,uint32_t instanceCount=1) {
  if(packets.size()>=maxPackets) throw std::runtime_error("Vulkan draw packet budget exceeded");
  Push state=push; state.options[0]=float(mode); packets.push_back({first,count,instanceFirst,instanceCount,kind,state});
 }
 void capacity(size_t n) { if(n>maxVertices-vertices.size()) throw std::runtime_error("Vulkan vertex budget exceeded"); }
 void begin(uint32_t w,uint32_t h) {
  if(submitted) {
   check(vkWaitForFences(device,1,&fence,VK_TRUE,3000000000ULL),"previous frame fence");
   uint64_t q[2]{}; check(vkGetQueryPoolResults(device,queries,0,2,sizeof(q),q,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT),"game GPU timestamps"); uint64_t mask=timestampBits==64?UINT64_MAX:((1ULL<<timestampBits)-1); gpuMs=double((q[1]-q[0])&mask)*props.limits.timestampPeriod/1e6;
   check(vkResetFences(device,1,&fence),"game reset fence"); submitted=false;
  }
  if(recreate) makeChain();
  if(!framebuffer||targetW!=w||targetH!=h) makeTarget(w,h);
  auto result=vkAcquireNextImageKHR(device,chain,1000000000ULL,acquired,VK_NULL_HANDLE,&imageIndex);
  if(result==VK_ERROR_OUT_OF_DATE_KHR) { makeChain(); result=vkAcquireNextImageKHR(device,chain,1000000000ULL,acquired,VK_NULL_HANDLE,&imageIndex); }
  if(result==VK_SUBOPTIMAL_KHR) recreate=true; else check(result,"game acquire");
  vertices.clear(); instances.assign(3,0); packets.clear();
 }
 void presentation() {
  if(!past) return; uint32_t n=0; check(past(device,chain,&n,nullptr),"game timing count"); if(!n) return;
 pastTimes.resize(n); auto result=past(device,chain,&n,pastTimes.data()); if(result!=VK_INCOMPLETE) check(result,"game past timings");
  std::sort(pastTimes.begin(),pastTimes.begin()+n,[](const auto& a,const auto& b){return a.presentID<b.presentID;});
  for(uint32_t i=0;i<n;i++) { const auto& t=pastTimes[i]; if(t.presentID<=lastPresentID||!t.actualPresentTime) continue; if(t.presentID==lastPresentID+1 && lastPresentNs && t.actualPresentTime>lastPresentNs) { intervals[intervalCount%intervals.size()]=double(t.actualPresentTime-lastPresentNs)/1e6; ++intervalCount; } lastPresentID=t.presentID; lastPresentNs=t.actualPresentTime; }
 }
 void end() {
  std::memcpy(mapped,vertices.data(),vertices.size()*sizeof(LitVertex)); std::memcpy(static_cast<char*>(mapped)+instanceOffset,instances.data(),instances.size()*sizeof(float));
  check(vkResetCommandBuffer(command,0),"game reset command"); VkCommandBufferBeginInfo begin{}; begin.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; check(vkBeginCommandBuffer(command,&begin),"game begin command"); vkCmdResetQueryPool(command,queries,0,2); vkCmdWriteTimestamp(command,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,queries,0);
  VkClearValue clears[2]{}; clears[0].color={{.025f,.035f,.055f,1}}; clears[1].depthStencil={1,0}; VkRenderPassBeginInfo rb{}; rb.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO; rb.renderPass=pass; rb.framebuffer=framebuffer; rb.renderArea={{0,0},{targetW,targetH}}; rb.clearValueCount=2; rb.pClearValues=clears; vkCmdBeginRenderPass(command,&rb,VK_SUBPASS_CONTENTS_INLINE);
  VkViewport viewport{0,0,float(targetW),float(targetH),0,1}; VkRect2D rect{{0,0},{targetW,targetH}}; vkCmdSetViewport(command,0,1,&viewport); vkCmdSetScissor(command,0,1,&rect);
  for(const auto& packet:packets) {
   vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,pipelines[packet.kind]); vkCmdPushConstants(command,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(Push),&packet.push);
   VkBuffer buffers[]={buffer,buffer}; VkDeviceSize offsets[]={VkDeviceSize(packet.first)*sizeof(LitVertex),instanceOffset+VkDeviceSize(packet.instanceFirst)*3*sizeof(float)}; vkCmdBindVertexBuffers(command,0,2,buffers,offsets); vkCmdDraw(command,packet.count,packet.instances,0,0);
  }
  vkCmdEndRenderPass(command);
  VkImageMemoryBarrier barrier{}; barrier.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED; barrier.image=images[imageIndex]; barrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}; barrier.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED; barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; barrier.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
  vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
  VkImageBlit blit{}; blit.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1}; blit.dstSubresource=blit.srcSubresource; blit.srcOffsets[1]={int32_t(targetW),int32_t(targetH),1}; blit.dstOffsets[1]={int32_t(extent.width),int32_t(extent.height),1}; vkCmdBlitImage(command,color,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,images[imageIndex],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&blit,filter);
  barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; barrier.newLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; barrier.dstAccessMask=0; vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,nullptr,0,nullptr,1,&barrier);
  vkCmdWriteTimestamp(command,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,queries,1); check(vkEndCommandBuffer(command),"game end command");
  VkPipelineStageFlags wait=VK_PIPELINE_STAGE_TRANSFER_BIT; VkSubmitInfo si{}; si.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO; si.waitSemaphoreCount=1; si.pWaitSemaphores=&acquired; si.pWaitDstStageMask=&wait; si.commandBufferCount=1; si.pCommandBuffers=&command; si.signalSemaphoreCount=1; si.pSignalSemaphores=&ready[imageIndex]; check(vkQueueSubmit(queue,1,&si,fence),"game submit"); submitted=true;
  VkPresentTimeGOOGLE time{++frameCount,0}; VkPresentTimesInfoGOOGLE ts{}; ts.sType=VK_STRUCTURE_TYPE_PRESENT_TIMES_INFO_GOOGLE; ts.swapchainCount=1; ts.pTimes=&time;
  VkPresentInfoKHR pi{}; pi.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR; pi.pNext=timing?&ts:nullptr; pi.waitSemaphoreCount=1; pi.pWaitSemaphores=&ready[imageIndex]; pi.swapchainCount=1; pi.pSwapchains=&chain; pi.pImageIndices=&imageIndex;
  auto result=vkQueuePresentKHR(queue,&pi); if(result==VK_SUBOPTIMAL_KHR||result==VK_ERROR_OUT_OF_DATE_KHR) recreate=true; else check(result,"game present"); presentation();
  if(frameCount%120==0) {
   const auto n=std::min(intervalCount,intervals.size()); auto sorted=intervals; std::sort(sorted.begin(),sorted.begin()+n); double median=n?sorted[n/2]:-1,p99=n?sorted[std::min(n-1,size_t(std::ceil(double(n)*.99))-1)]:-1;
   __android_log_print(ANDROID_LOG_INFO,"RamenVk","frame=%u gpu_ms=%.3f present_median_ms=%.3f present_p99_ms=%.3f present_samples=%zu target=%ux%u vertices=%zu draws=%zu lazy_depth=%d",frameCount,gpuMs,median,p99,n,targetW,targetH,vertices.size(),packets.size(),lazyDepth?1:0);
  }
 }
};
VkGame::VkGame():p(std::make_unique<Impl>()) {}
VkGame::~VkGame()=default;
void VkGame::initialize(ANativeWindow* window) { p->initialize(window); }
std::string VkGame::deviceName() const { return p->props.deviceName; }
void VkGame::begin(int w,int h) { if(w<=0||h<=0) throw std::runtime_error("Invalid game render target"); p->begin(uint32_t(w),uint32_t(h)); }
void VkGame::camera(const CameraFrame& c,float aspect,float halfHeight,bool indoor) {
 p->push={{c.panX,c.panZ,c.tiltY,c.tiltZ},{c.offsetY,1.f/(halfHeight*aspect),1.f/halfHeight,0},{0,indoor?1.f:0.f,0,0}};
}
void VkGame::clip(const float* v,size_t count,float r,float g,float b,bool lines) {
 p->capacity(count); auto first=uint32_t(p->vertices.size()); for(size_t i=0;i<count;i++) p->vertices.push_back({v[i*4],v[i*4+1],v[i*4+2],0,0,0,r,g,b,v[i*4+3]}); p->add(first,uint32_t(count),0,lines?2:0);
}
void VkGame::model(const Model& model) {
 auto first=uint32_t(p->vertices.size()); for(const auto& part:model.parts) { p->capacity(part.mesh.vertices.size()); for(const auto& v:part.mesh.vertices) p->vertices.push_back(litVertex(v,part.r,part.g,part.b)); } auto count=uint32_t(p->vertices.size())-first; if(count) p->add(first,count,1);
}
void VkGame::shadow(float x,float z,float rx,float rz,float opacity) {
 constexpr int n=20; p->capacity(n*3); auto first=uint32_t(p->vertices.size());
 for(int i=0;i<n;i++) { float a=float(i)*6.2831853f/n,b=float(i+1)*6.2831853f/n; p->vertices.push_back({x,.035f,z,0,1,0,1,1,1,opacity}); p->vertices.push_back({x+std::cos(a)*rx,.035f,z+std::sin(a)*rz,0,1,0,1,1,1,0}); p->vertices.push_back({x+std::cos(b)*rx,.035f,z+std::sin(b)*rz,0,1,0,1,1,1,0}); } p->add(first,n*3,2,1);
}
void VkGame::scatter(float progress) {
 static const auto mesh=sphereMesh(1,4,8); p->capacity(mesh.vertices.size());
 // A scene can draw normal eggs and the probe fixture; reuse one instance block.
 if(p->instances.size()==3) for(int i=0;i<kDecorativeEggs;i++) { auto pos=scatterEgg(i,progress); p->instances.insert(p->instances.end(),{pos.x,pos.y,pos.z}); }
 auto first=uint32_t(p->vertices.size()); for(const auto& v:mesh.vertices) p->vertices.push_back(litVertex(v,1,1,1)); p->add(first,uint32_t(mesh.vertices.size()),3,0,1,kDecorativeEggs);
}
void VkGame::end() { p->end(); }
}
