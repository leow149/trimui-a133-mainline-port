// Time a full-screen textured pass into a LINEAR vs OPTIMAL render target on the PowerVR driver.
// Mimics what a compositor does per output frame: sample a client texture, write the scan-out buffer.
// Usage: vkpass [w=720] [H=1280] [rt=linear|optimal] [src=linear|optimal|none] [reps=60]
//               [draws=1] [shader=tex|flat] [rot=0|1] [blend=0|1] [under=0|1] [load=clear|load|dontcare] [batch=1] [fmt=rgba|bgrx|565]
// Prints the per-submit wall time (submit .. fence signalled): min / median / max in ms.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vulkan/vulkan.h>
#include <pthread.h>
#include <stdatomic.h>
#include "lin_vert.h"
#include "lin_frag.h"
#include "flat_frag.h"
#include "lin_rot_vert.h"

#define CHECK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { \
	fprintf(stderr, "%s:%d %s = %d\n", __FILE__, __LINE__, #x, r_); exit(1); } } while (0)

static VkPhysicalDevice pd;
static VkDevice dev;

static uint32_t mem_type(uint32_t bits, VkMemoryPropertyFlags want)
{
	VkPhysicalDeviceMemoryProperties mp;
	vkGetPhysicalDeviceMemoryProperties(pd, &mp);
	for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
		if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want)
			return i;
	fprintf(stderr, "no memory type\n");
	exit(1);
}

static double now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

static int cmpd(const void *a, const void *b)
{
	double x = *(const double *)a, y = *(const double *)b;
	return x < y ? -1 : x > y;
}

static const char *arg(int argc, char **argv, const char *key, const char *def)
{
	size_t n = strlen(key);
	for (int i = 1; i < argc; i++)
		if (!strncmp(argv[i], key, n) && argv[i][n] == '=')
			return argv[i] + n + 1;
	return def;
}

static VkImage mkimage(uint32_t W, uint32_t H, VkFormat f, VkImageTiling t, VkImageUsageFlags u,
		       VkDeviceMemory *mem)
{
	VkImageCreateInfo ci = { .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D, .format = f, .extent = { W, H, 1 }, .mipLevels = 1,
		.arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = t, .usage = u,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED };
	VkImage img;
	CHECK(vkCreateImage(dev, &ci, NULL, &img));
	VkMemoryRequirements mr;
	vkGetImageMemoryRequirements(dev, img, &mr);
	VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = mr.size, .memoryTypeIndex = mem_type(mr.memoryTypeBits, 0) };
	CHECK(vkAllocateMemory(dev, &mai, NULL, mem));
	CHECK(vkBindImageMemory(dev, img, *mem, 0));
	return img;
}

static atomic_int g_next, g_total; static int g_to; static VkRenderPass *g_rps; static VkPipelineLayout g_pl; static VkVertexInputBindingDescription *g_vb; static VkVertexInputAttributeDescription *g_va;
static void *work(void *arg)
{
	static const int bl[][3] = { { -1 }, { 6, 7, 0 }, { 6, 1, 0 }, { 1, 1, 0 }, { 4, 0, 0 }, { 8, 7, 0 }, { 6, 7, 1 }, { 6, 7, 2 }, { 1, 1, 3 }, { 10, 11, 0 }, { 9, 5, 0 }, { 0, 2, 0 } };
	int i; while ((i = atomic_fetch_add(&g_next, 1)) < g_to) {
		VkShaderModule m[2]; static __thread uint32_t code[2][20000]; int ok = 1;
		for (int k = 0; k < 2; k++) { char p[200]; sprintf(p, "%s/%05d.%s.spv", getenv("DIR") ? getenv("DIR") : "fuzz", i, k ? "frag" : "vert"); FILE *f = fopen(p, "rb"); if (!f) { ok = 0; break; } size_t sz = fread(code[k], 1, sizeof code[k], f); fclose(f);
			VkShaderModuleCreateInfo mi = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sz, .pCode = code[k] }; CHECK(vkCreateShaderModule(dev, &mi, NULL, &m[k])); }
		if (!ok) continue;
		fprintf(stderr, "PAIR %d\n", i);
		for (int v = 0; v < 4; v++) { int b = v ? (i * 3 + v) % 12 : 0, mask = (i + v) % 5 == 4 ? 7 : (i + v) % 7 == 6 ? 8 : 15;
			VkPipelineShaderStageCreateInfo st[2] = { { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = m[0], .pName = "main" }, { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = m[1], .pName = "main" } };
			VkPipelineVertexInputStateCreateInfo vi = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = g_vb, .vertexAttributeDescriptionCount = 7, .pVertexAttributeDescriptions = g_va };
			VkPipelineInputAssemblyStateCreateInfo ia = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
			VkPipelineViewportStateCreateInfo vps = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 };
			VkPipelineRasterizationStateCreateInfo rs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f };
			VkPipelineMultisampleStateCreateInfo ms = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1 };
			VkPipelineDepthStencilStateCreateInfo dss = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, .depthTestEnable = 1, .depthWriteEnable = v & 1, .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL };
			VkPipelineColorBlendAttachmentState ca = { .colorWriteMask = mask }; if (bl[b][0] >= 0) { ca.blendEnable = 1; ca.srcColorBlendFactor = ca.srcAlphaBlendFactor = bl[b][0]; ca.dstColorBlendFactor = ca.dstAlphaBlendFactor = bl[b][1]; ca.colorBlendOp = ca.alphaBlendOp = bl[b][2]; if (v == 2) { ca.srcAlphaBlendFactor = 1; ca.dstAlphaBlendFactor = 0; ca.alphaBlendOp = 0; } }
			VkPipelineColorBlendStateCreateInfo cb = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ca };
			VkDynamicState ds[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS, VK_DYNAMIC_STATE_STENCIL_REFERENCE }; VkPipelineDynamicStateCreateInfo dy = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 4, .pDynamicStates = ds };
			VkGraphicsPipelineCreateInfo gi = { .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pDepthStencilState = &dss, .pColorBlendState = &cb, .pDynamicState = &dy, .layout = g_pl, .renderPass = g_rps[(i + v) % 6 == 5] };
			VkPipeline p; CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gi, NULL, &p)); vkDestroyPipeline(dev, p, NULL); atomic_fetch_add(&g_total, 1); }
	}
	return NULL;
}

int main(int argc, char **argv)
{
	int from = atoi(argv[1]), to = atoi(argv[2]);
	VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_0 };
	VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app };
	VkInstance inst;
	CHECK(vkCreateInstance(&ici, NULL, &inst));
	uint32_t n = 1;
	vkEnumeratePhysicalDevices(inst, &n, &pd);
	float prio = 1.0f;
	VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		.queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio };
	VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.queueCreateInfoCount = 1, .pQueueCreateInfos = &qci };
	VkPhysicalDeviceFeatures sup, en = { 0 }; vkGetPhysicalDeviceFeatures(pd, &sup); en.robustBufferAccess = getenv("ROBUST") != NULL; en.shaderClipDistance = sup.shaderClipDistance; en.depthClamp = sup.depthClamp; en.fragmentStoresAndAtomics = 0; dci.pEnabledFeatures = &en;
	CHECK(vkCreateDevice(pd, &dci, NULL, &dev));
	VkQueue q;
	vkGetDeviceQueue(dev, 0, 0, &q);


	VkFormat fmts[2] = { VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R5G6B5_UNORM_PACK16 }; VkRenderPass rps[2];
	for (int f = 0; f < 2; f++) {
		VkAttachmentDescription att[2] = { { .format = fmts[f], .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .finalLayout = VK_IMAGE_LAYOUT_GENERAL, .initialLayout = VK_IMAGE_LAYOUT_GENERAL },
			{ .format = VK_FORMAT_D24_UNORM_S8_UINT, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .finalLayout = VK_IMAGE_LAYOUT_GENERAL, .initialLayout = VK_IMAGE_LAYOUT_GENERAL } };
		VkAttachmentReference cr = { 0, VK_IMAGE_LAYOUT_GENERAL }, dr = { 1, VK_IMAGE_LAYOUT_GENERAL };
		VkSubpassDescription sp = { .colorAttachmentCount = 1, .pColorAttachments = &cr, .pDepthStencilAttachment = &dr };
		VkRenderPassCreateInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 2, .pAttachments = att, .subpassCount = 1, .pSubpasses = &sp };
		CHECK(vkCreateRenderPass(dev, &ri, NULL, &rps[f]));
	}
	VkDescriptorSetLayoutBinding bi[6]; for (int i = 0; i < 6; i++) bi[i] = (VkDescriptorSetLayoutBinding){ i, i < 3 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT, NULL };
	VkDescriptorSetLayoutCreateInfo di = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 6, .pBindings = bi }; VkDescriptorSetLayout dsl; CHECK(vkCreateDescriptorSetLayout(dev, &di, NULL, &dsl));
	VkPipelineLayoutCreateInfo pi = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl }; VkDescriptorSetLayoutBinding zu[2], zt[4]; for (int i = 0; i < 2; i++) zu[i] = (VkDescriptorSetLayoutBinding){ i * 4, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT, NULL };
	for (int i = 0; i < 4; i++) zt[i] = (VkDescriptorSetLayoutBinding){ 128 + i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT, NULL };
	VkDescriptorSetLayoutCreateInfo zi[3] = { { .sType = di.sType, .bindingCount = 2, .pBindings = zu }, { .sType = di.sType }, { .sType = di.sType, .bindingCount = 4, .pBindings = zt } }; VkDescriptorSetLayout zs[3]; VkPushConstantRange zp = { VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT, 0, 128 };
	if (getenv("ZINK")) { for (int i = 0; i < 3; i++) CHECK(vkCreateDescriptorSetLayout(dev, &zi[i], NULL, &zs[i])); pi.setLayoutCount = 3; pi.pSetLayouts = zs; pi.pushConstantRangeCount = 1; pi.pPushConstantRanges = &zp; }
	VkPipelineLayout pl; CHECK(vkCreatePipelineLayout(dev, &pi, NULL, &pl));
	VkVertexInputBindingDescription vb = { 0, 64, 0 }; VkVertexInputAttributeDescription va[7] = { { 5, 0, VK_FORMAT_R8G8B8A8_UNORM, 28 }, { 6, 0, VK_FORMAT_R8G8B8A8_UNORM, 32 }, { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R16G16_UNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 }, { 3, 0, VK_FORMAT_R8G8B8A8_SNORM, 20 }, { 4, 0, VK_FORMAT_R8G8B8A8_UNORM, 24 } };
	g_next = from; g_to = to; g_rps = rps; g_pl = pl; g_vb = &vb; g_va = va;
	int nt = argc > 3 ? atoi(argv[3]) : 1; pthread_t th[32]; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 16 << 20);
	for (int t = 0; t < nt; t++) pthread_create(&th[t], &at, work, NULL);
	for (int t = 0; t < nt; t++) pthread_join(th[t], NULL);
	{ FILE *f = fopen("/proc/self/maps", "r"); char l[600]; while (fgets(l, sizeof l, f)) if (strstr(l, "libvulkan_powervr")) { fprintf(stderr, "DRIVER %s", strchr(l, '/')); break; } }
	int total = g_total;
	printf("%d pipelines compiled\n", total); return 0;
}
