// ops W H: every kind of access to a picture that is stored turned, compared with the same access to a normal one (rotation 0 is run first as reference)
// headers as for pbe.c; needs the test driver, which takes the storage rotation from Mesa's internal struct wsi_image_create_info
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>
#include "pos_vert.h"
#include "pos_frag.h"
#define C(x) do { VkResult r_ = (x); if (r_) { printf("%d %s = %d\n", __LINE__, #x, r_); exit(1); } } while (0)
struct wsi_image_create_info { VkStructureType sType; const void *pNext; bool scanout, blit_src; unsigned store_rotation; };
static VkDevice d; static VkQueue q; static VkPhysicalDeviceMemoryProperties mp; static VkCommandPool cp; static VkCommandBuffer c; static int W, H;
static PFN_vkCmdBeginRenderingKHR beginR; static PFN_vkCmdEndRenderingKHR endR;
struct img { VkImage im; VkImageView v; VkDeviceMemory m; uint32_t *p; int w, h, rot; long pitch; };
static VkDeviceMemory mem(VkMemoryRequirements r, uint32_t **map)
{
	for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if (r.memoryTypeBits >> i & 1 && (mp.memoryTypes[i].propertyFlags & 6) == 6) {
		VkMemoryAllocateInfo a = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, r.size, i }; VkDeviceMemory m; C(vkAllocateMemory(d, &a, NULL, &m)); C(vkMapMemory(d, m, 0, VK_WHOLE_SIZE, 0, (void **)map)); return m; }
	printf("no memory type\n"); exit(1);
}
static void begin(void) { VkCommandBufferBeginInfo b = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; C(vkResetCommandPool(d, cp, 0)); C(vkBeginCommandBuffer(c, &b)); }
static void bar(void) { VkMemoryBarrier b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER, NULL, VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT }; vkCmdPipelineBarrier(c, 65536, 65536 | VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &b, 0, 0, 0, 0); }
static void go(void) { bar(); C(vkEndCommandBuffer(c)); VkSubmitInfo s = { VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &c }; C(vkQueueSubmit(q, 1, &s, 0)); C(vkQueueWaitIdle(q)); }
static struct img mk(int w, int h, int rot, int opt)
{
	struct img i = { .w = w, .h = h, .rot = rot }; struct wsi_image_create_info wi = { 1000001002, NULL, false, false, rot };
	VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .pNext = &wi, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = { w, h, 1 }, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .tiling = opt ? VK_IMAGE_TILING_OPTIMAL : VK_IMAGE_TILING_LINEAR,
		.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT };
	C(vkCreateImage(d, &ii, NULL, &i.im)); VkMemoryRequirements r; vkGetImageMemoryRequirements(d, i.im, &r); i.m = mem(r, &i.p); C(vkBindImageMemory(d, i.im, i.m, 0)); memset(i.p, 0x55, r.size);
	if (!opt) { VkImageSubresource s = { 1, 0, 0 }; VkSubresourceLayout l; vkGetImageSubresourceLayout(d, i.im, &s, &l); i.pitch = l.rowPitch / 4; if (r.size < l.rowPitch * (rot & 1 ? w : h)) printf("too small\n"); }
	VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = i.im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = ii.format, .subresourceRange = { 1, 0, 1, 0, 1 } }; C(vkCreateImageView(d, &vi, NULL, &i.v));
	begin(); VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, NULL, 0, VK_ACCESS_MEMORY_WRITE_BIT, 0, VK_IMAGE_LAYOUT_GENERAL, -1, -1, i.im, vi.subresourceRange }; vkCmdPipelineBarrier(c, 65536, 65536, 0, 0, 0, 0, 0, 1, &b); go(); return i;
}
static uint32_t px(struct img *i, int x, int y) { int X = x, Y = y; if (i->rot == 1) X = i->h - 1 - y, Y = x; if (i->rot == 2) X = i->w - 1 - x, Y = i->h - 1 - y; if (i->rot == 3) X = y, Y = i->w - 1 - x; return i->p[Y * i->pitch + X]; }
static uint32_t *ref[64]; static int nr, pass, fails; static uint32_t *bp; static VkBuffer bu; static long bsize;
static void check(const char *what, struct img *i)
{
	long n = i ? (long)i->w * i->h : bsize; uint32_t *o = malloc(n * 4); if (i) { for (int y = 0; y < i->h; y++) for (int x = 0; x < i->w; x++) o[(long)y * i->w + x] = px(i, x, y); } else memcpy(o, bp, n * 4);
	if (!pass) { ref[nr++] = o; long same = 0; for (long k = 0; k < n; k++) same += o[k] == o[0]; if (same == n) printf("reference '%s' has one colour only\n", what); return; }
	uint32_t *r = ref[nr++]; long bad = 0, first = -1; int max = 0; for (long k = 0; k < n; k++) if (o[k] != r[k]) { bad++; if (first < 0) first = k; for (int s = 0; s < 32; s += 8) { int e = abs((int)(o[k] >> s & 255) - (int)(r[k] >> s & 255)); if (e > max) max = e; } }
	int w = i ? i->w : 157; printf("  rot %d %-34s %s", pass, what, bad ? "WRONG" : "ok"); if (bad) { printf(" %ld of %ld, largest difference %d, first at %ld,%ld", bad, n, max, first % w, first / w); if (getenv("SHOW")) printf(" (%06x, reference %06x)", o[first] & 0xffffff, r[first] & 0xffffff); fails++; } printf("\n"); free(o);
}
int main(int ac, char **av)
{
	W = atoi(av[1]); H = atoi(av[2]);
	VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_2 }; VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai }; VkInstance in; C(vkCreateInstance(&ici, NULL, &in));
	VkPhysicalDevice pds[4], pd = 0; uint32_t n = 4; vkEnumeratePhysicalDevices(in, &n, pds); for (uint32_t i = 0; i < n; i++) { VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (strstr(p.deviceName, "PowerVR")) pd = pds[i]; } if (!pd) { printf("no PowerVR\n"); return 1; }
	vkGetPhysicalDeviceMemoryProperties(pd, &mp); float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, 0, 1, &pr }; const char *ex[] = { "VK_KHR_dynamic_rendering" }; VkPhysicalDeviceDynamicRenderingFeatures df = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES, NULL, 1 };
	VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &df, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .enabledExtensionCount = 1, .ppEnabledExtensionNames = ex }; C(vkCreateDevice(pd, &di, NULL, &d)); vkGetDeviceQueue(d, 0, 0, &q);
	beginR = (void *)vkGetDeviceProcAddr(d, "vkCmdBeginRenderingKHR"); endR = (void *)vkGetDeviceProcAddr(d, "vkCmdEndRenderingKHR");
	VkCommandPoolCreateInfo ci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; C(vkCreateCommandPool(d, &ci, NULL, &cp)); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, NULL, cp, 0, 1 }; C(vkAllocateCommandBuffers(d, &ca, &c));
	bsize = (long)W * H + 157 * 100; VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = bsize * 4, .usage = 3 }; C(vkCreateBuffer(d, &bi, NULL, &bu)); VkMemoryRequirements mr; vkGetBufferMemoryRequirements(d, bu, &mr); C(vkBindBufferMemory(d, bu, mem(mr, &bp), 0));
	VkRenderPass rp[2]; for (int l = 0; l < 2; l++) { VkAttachmentDescription at = { 0, VK_FORMAT_R8G8B8A8_UNORM, 1, l ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR, 0, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL }; VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_GENERAL };
		VkSubpassDescription sp = { .colorAttachmentCount = 1, .pColorAttachments = &ar }; VkRenderPassCreateInfo ri = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &at, .subpassCount = 1, .pSubpasses = &sp }; C(vkCreateRenderPass(d, &ri, NULL, &rp[l])); }
	VkShaderModule sm[2]; VkShaderModuleCreateInfo si[2] = { { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, NULL, 0, sizeof pos_vert, pos_vert }, { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, NULL, 0, sizeof pos_frag, pos_frag } }; for (int i = 0; i < 2; i++) C(vkCreateShaderModule(d, &si[i], NULL, &sm[i]));
	VkPushConstantRange pc = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 4 }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pc }; VkPipelineLayout pl; C(vkCreatePipelineLayout(d, &li, NULL, &pl));
	VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, sm[0], "main" }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm[1], "main" } };
	VkPipelineVertexInputStateCreateInfo vs = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST }; VkViewport vp = { 0, 0, W, H, 0, 1 }; VkRect2D sc = { { 0, 0 }, { W, H } };
	VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc }; VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1 }; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1 };
	VkPipelineColorBlendAttachmentState ba = { .colorWriteMask = 15 }; VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ba };
	VkGraphicsPipelineCreateInfo gi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vs, .pInputAssemblyState = &ia, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cb, .layout = pl, .renderPass = rp[0] }; VkPipeline pi; C(vkCreateGraphicsPipelines(d, 0, 1, &gi, NULL, &pi));
	VkClearValue bg = { { { 0.2, 0.4, 0.6, 1 } } }; VkClearAttachment cl = { 1, 0, { { { 1, 0, 0.5, 1 } } } }; VkClearRect cr = { { { 41, 23 }, { 77, 51 } }, 0, 1 }; VkImageSubresourceLayers sl = { 1, 0, 0, 1 }; VkImageSubresourceRange sr = { 1, 0, 1, 0, 1 }; int z = 0; const VkImageLayout G = VK_IMAGE_LAYOUT_GENERAL;
	for (pass = 0; pass < 4; pass++) { nr = 0; struct img R = mk(W, H, pass, 0), S = mk(W, H, pass, 0), L = mk(W, H, 0, 0), O = mk(W, H, 0, 1); VkFramebuffer fb; VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp[0], 1, &R.v, W, H, 1 }; C(vkCreateFramebuffer(d, &fi, NULL, &fb));
#define DRAW do { VkRenderPassBeginInfo b = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp[0], fb, { { 0, 0 }, { W, H } }, 1, &bg }; vkCmdBeginRenderPass(c, &b, 0); vkCmdBindPipeline(c, 0, pi); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 4, &z); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRenderPass(c); bar(); } while (0)
#define OPT(dst) do { VkImageCopy k = { sl, { 0 }, sl, { 0 }, { W, H, 1 } }; vkCmdCopyImage(c, O.im, G, (dst).im, G, 1, &k); } while (0)
#define CLR(i) do { VkClearColorValue v = { { 0, 1, 0, 1 } }; vkCmdClearColorImage(c, (i).im, G, &v, 1, &sr); bar(); } while (0)
		begin(); DRAW; go(); check("draw everything", &R);
		for (int a = 0; a < 2; a++) { VkRect2D ar = a ? (VkRect2D){ { 33, 17 }, { W / 2, H / 2 } } : (VkRect2D){ { 0, 0 }, { W, H } };
			begin(); DRAW; VkRenderPassBeginInfo b = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp[1], fb, ar }; vkCmdBeginRenderPass(c, &b, 0); vkCmdClearAttachments(c, 1, &cl, 1, &cr); vkCmdEndRenderPass(c); go(); check(a ? "continue, part, render pass" : "continue, render pass", &R);
			begin(); DRAW; VkRenderingAttachmentInfo at = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = R.v, .imageLayout = G, .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD }; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = ar, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &at };
			beginR(c, &ri); vkCmdClearAttachments(c, 1, &cl, 1, &cr); endR(c); go(); check(a ? "continue, part, dynamic" : "continue, dynamic", &R); }
		begin(); DRAW; VkRenderPassBeginInfo b = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp[0], fb, { { 35, 19 }, { 101, 77 } }, 1, &bg }; vkCmdBeginRenderPass(c, &b, 0); vkCmdEndRenderPass(c); go(); check("clear part in a pass", &R);
		VkBufferImageCopy bc = { 0, 0, 0, sl, { 0 }, { W, H, 1 } }, bp1 = { 0, 157, 0, sl, { 37, 21 }, { 151, 99, 1 } };
		memset(bp, 0, bsize * 4); begin(); DRAW; vkCmdCopyImageToBuffer(c, R.im, G, bu, 1, &bc); go(); check("read back", NULL);
		memset(bp, 0, bsize * 4); begin(); vkCmdCopyImageToBuffer(c, R.im, G, bu, 1, &bp1); go(); check("read back, part, odd row length", NULL);
		for (long k = 0; k < bsize; k++) bp[k] = k * 2654435761u; begin(); vkCmdCopyBufferToImage(c, bu, R.im, G, 1, &bc); go(); check("upload", &R);
		begin(); DRAW; vkCmdCopyBufferToImage(c, bu, R.im, G, 1, &bp1); go(); check("upload, part, odd row length", &R);
		VkImageCopy ic = { sl, { 0 }, sl, { 0 }, { W, H, 1 } }, ip = { sl, { 21, 13 }, sl, { 50, 70 }, { 131, 87, 1 } };
		begin(); DRAW; CLR(O); vkCmdCopyImage(c, R.im, G, O.im, G, 1, &ic); bar(); OPT(L); go(); check("copy to texture", &L);
		begin(); CLR(O); vkCmdCopyImage(c, R.im, G, O.im, G, 1, &ip); bar(); OPT(L); go(); check("copy to texture, part", &L);
		begin(); DRAW; vkCmdCopyImage(c, R.im, G, O.im, G, 1, &ic); bar(); CLR(R); vkCmdCopyImage(c, O.im, G, R.im, G, 1, &ip); go(); check("copy from texture, part", &R);
		begin(); DRAW; CLR(S); vkCmdCopyImage(c, R.im, G, S.im, G, 1, &ip); go(); check("copy between turned, part", &S);
		begin(); DRAW; CLR(L); vkCmdCopyImage(c, R.im, G, L.im, G, 1, &ip); go(); check("copy to normal linear, part", &L);
		static const struct { const char *n; VkOffset3D a0, a1, b0, b1; VkFilter f; } B[] = { { "nearest, smaller", { 5, 7 }, { 205, 107, 1 }, { 30, 40 }, { 130, 90, 1 }, 0 }, { "nearest, larger, mirrored x", { 5, 7 }, { 105, 57, 1 }, { 230, 40 }, { 30, 140, 1 }, 0 },
			{ "mirrored y", { 0, 0 }, { 200, 150, 1 }, { 0, 150 }, { 200, 0, 1 }, 0 }, { "smooth, larger", { 5, 7 }, { 105, 57, 1 }, { 30, 40 }, { 263, 163, 1 }, 1 }, { "smooth, smaller, both mirrored", { 9, 7 }, { 209, 157, 1 }, { 263, 163 }, { 30, 40, 1 }, 1 } };
		for (int k = 0; k < 5; k++) { char s[64]; VkImageBlit ib = { sl, { B[k].a0, B[k].a1 }, sl, { B[k].b0, B[k].b1 } };
			begin(); DRAW; CLR(O); vkCmdBlitImage(c, R.im, G, O.im, G, 1, &ib, B[k].f); bar(); OPT(L); go(); sprintf(s, "blit from, %s", B[k].n); check(s, &L);
			begin(); DRAW; vkCmdCopyImage(c, R.im, G, O.im, G, 1, &ic); bar(); CLR(R); vkCmdBlitImage(c, O.im, G, R.im, G, 1, &ib, B[k].f); go(); sprintf(s, "blit to, %s", B[k].n); check(s, &R); }
	}
	printf("%d checks per angle, %d wrong in total\n", nr, fails); return !!fails;
}
