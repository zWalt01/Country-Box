// Country-Box: anti-aliasing on the present path (gfx_window.c present_image). MP4_ANTI_ALIASING=off|fxaa|smaa picks it;
// the change applies at the next frame.
//
// Both are post-process filters of the finished picture, so they work the same in Returns HD and Tropical Freeze, in
// each of their versions: nothing here knows which game made the frame. They run on the picture at the size the game
// drew it (before any scaling to the window, so FSR 1 and the bilinear blit both get an anti-aliased picture):
//   fxaa  extract, FXAA (shaders/fxaa.comp: written for this project, in the manner of Lottes' FXAA)
//   smaa  extract, edge detection, blending weights, neighbourhood blending: SMAA 1x of Jimenez et al. (MIT,
//         shaders/smaa/SMAA.hlsl, unmodified; its two lookup tables are runtime/smaa_tex.h)
// They see what the screen shows, HUD and text included, and cannot tell the 3D scene from the interface; SMAA's
// edge detector leaves most text alone, FXAA softens it a little. Neither uses the game's depth or motion, so neither
// is temporal and neither has any ghosting.
//
// Per frame (all compute, one queue): `extract` copies the picture's crop rectangle of the game's image into an RGBA16F
// image of the picture's size (through a view of the format the caller passes: a UNORM view of an sRGB frame on a
// UNORM swapchain, so the encoded values go through unchanged, the same as vk_fsr.c reads them); the filter reads that
// and writes a second RGBA16F image, which vk_aa_record returns. The caller presents it in the game's image's place:
// vk_fsr_record scales it, or the plain blit does. Cost: three compute passes for FXAA, five for SMAA, over the
// picture's size; nothing on the game's draws.
//
// Images are shared by all slots, as in vk_fsr.c: each frame's first barrier orders it after the previous frame's
// reads (one queue, so a barrier covers earlier submissions). The source view of slot s is destroyed when slot s
// records again: present_image has waited for that slot's fence.
#include "gfx.h"
#include "vk.h"

#include <string.h>

#include "aa_extract_spv.h"
#include "cfg.h"
#include "fxaa_spv.h"
#include "host.h"
#include "smaa_blend_spv.h"
#include "smaa_edges_spv.h"
#include "smaa_tex.h"
#include "smaa_weights_spv.h"

#define SLOTS 8

enum { AA_OFF, AA_FXAA, AA_SMAA };

typedef struct {
    VkImage img;
    VmaAllocation alloc;
    VkImageView view;
} AaImage;

static struct {
    int tried, ok;
    PFN_vkCmdPushDescriptorSetKHR push;
    VkDescriptorSetLayout dsl;
    VkPipelineLayout layout;
    VkPipeline extract, fxaa, edges, weights, blend;
    VkSampler linear, nearest;
    AaImage in, out;               // the picture, the filtered picture
    AaImage edge_img, weight_img;  // SMAA's two intermediates (made when SMAA first runs)
    uint32_t w, h;                 // their size
    AaImage area, search;          // SMAA's lookup tables
    VkBuffer stage;                // their staging buffer, kept until release (about 180 KiB)
    VmaAllocation stage_alloc;
    int tables;                    // 0 not made, 1 made and uploaded into the recording command buffer
    VkImageView src_view[SLOTS];   // the source view each slot's last frame read
    int logged, logged_smaa;
} A;

static int aa_mode(void) {
    const char *v = cfg_value("MP4_ANTI_ALIASING");
    if (!strcmp(v, "fxaa")) return AA_FXAA;
    if (!strcmp(v, "smaa")) return AA_SMAA;
    return AA_OFF;
}

static VkPipeline make_pipeline(VkCtx *c, const uint32_t *code, size_t size) {
    VkShaderModuleCreateInfo mi = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = size, .pCode = code};
    VkShaderModule m = VK_NULL_HANDLE;
    if (vkCreateShaderModule(c->device, &mi, NULL, &m) != VK_SUCCESS) return VK_NULL_HANDLE;
    VkComputePipelineCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
                                      .stage = {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                                                .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = m, .pName = "main"},
                                      .layout = A.layout};
    VkPipeline p = VK_NULL_HANDLE;
    if (vkCreateComputePipelines(c->device, VK_NULL_HANDLE, 1, &ci, NULL, &p) != VK_SUCCESS) p = VK_NULL_HANDLE;
    vkDestroyShaderModule(c->device, m, NULL);
    return p;
}

static int init(VkCtx *c) {
    A.tried = 1;
    A.push = (PFN_vkCmdPushDescriptorSetKHR)vkGetDeviceProcAddr(c->device, "vkCmdPushDescriptorSetKHR");
    if (!A.push) {
        rt_log("vk: anti-aliasing off: no VK_KHR_push_descriptor");
        return 0;
    }
    // Bindings 0..2: sampled images (a pass uses the first one or two or three), 3: the storage image it writes.
    VkDescriptorSetLayoutBinding b[4];
    for (int i = 0; i < 4; i++)
        b[i] = (VkDescriptorSetLayoutBinding){.binding = (uint32_t)i,
                                              .descriptorType = i < 3 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
                                                                      : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                                              .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT};
    VkDescriptorSetLayoutCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                                           .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR,
                                           .bindingCount = 4, .pBindings = b};
    VkPushConstantRange pr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 32};
    VkPipelineLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1,
                                     .pSetLayouts = &A.dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pr};
    VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_LINEAR,
                              .minFilter = VK_FILTER_LINEAR, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                              .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                              .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                              .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .maxLod = 0};
    VkSamplerCreateInfo sn = si;
    sn.magFilter = sn.minFilter = VK_FILTER_NEAREST;
    if (vkCreateDescriptorSetLayout(c->device, &dci, NULL, &A.dsl) != VK_SUCCESS ||
        vkCreatePipelineLayout(c->device, &li, NULL, &A.layout) != VK_SUCCESS ||
        vkCreateSampler(c->device, &si, NULL, &A.linear) != VK_SUCCESS ||
        vkCreateSampler(c->device, &sn, NULL, &A.nearest) != VK_SUCCESS ||
        !(A.extract = make_pipeline(c, aa_extract_spv, sizeof aa_extract_spv)) ||
        !(A.fxaa = make_pipeline(c, fxaa_spv, sizeof fxaa_spv)) ||
        !(A.edges = make_pipeline(c, smaa_edges_spv, sizeof smaa_edges_spv)) ||
        !(A.weights = make_pipeline(c, smaa_weights_spv, sizeof smaa_weights_spv)) ||
        !(A.blend = make_pipeline(c, smaa_blend_spv, sizeof smaa_blend_spv))) {
        rt_log("vk: anti-aliasing off: its pipelines could not be created");
        return 0;
    }
    rt_log("vk: anti-aliasing (FXAA, SMAA) ready for the present");
    return A.ok = 1;
}

static void free_image(VkCtx *c, AaImage *i) {
    if (i->view) vkDestroyImageView(c->device, i->view, NULL);
    if (i->img) vmaDestroyImage(c->vma, i->img, i->alloc);
    memset(i, 0, sizeof *i);
}

static int make_image(VkCtx *c, AaImage *i, VkFormat fmt, uint32_t w, uint32_t h, VkImageUsageFlags usage) {
    VkImageCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt,
                            .extent = {w, h, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
                            .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = usage};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    memset(i, 0, sizeof *i);
    if (vmaCreateImage(c->vma, &ci, &ai, &i->img, &i->alloc, NULL) != VK_SUCCESS) {
        memset(i, 0, sizeof *i);
        return 0;
    }
    VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = i->img,
                                .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = fmt,
                                .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vi, NULL, &i->view) != VK_SUCCESS) {
        i->view = VK_NULL_HANDLE;
        free_image(c, i);
        return 0;
    }
    return 1;
}

static void free_frame_images(VkCtx *c) {
    free_image(c, &A.in);
    free_image(c, &A.out);
    free_image(c, &A.edge_img);
    free_image(c, &A.weight_img);
    A.w = A.h = 0;
}

static int ensure_images(VkCtx *c, uint32_t w, uint32_t h, int smaa) {
    if (!(A.in.img && A.w == w && A.h == h)) {
        // A size change: earlier presents may still read the old images. vkDeviceWaitIdle needs every queue
        // externally synchronized, so it holds the queue lock like a submission.
        vk_queue_lock();
        vkDeviceWaitIdle(c->device);
        vk_queue_unlock();
        free_frame_images(c);
        const VkImageUsageFlags use = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        if (!make_image(c, &A.in, VK_FORMAT_R16G16B16A16_SFLOAT, w, h, use) ||
            !make_image(c, &A.out, VK_FORMAT_R16G16B16A16_SFLOAT, w, h, use | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) {
            free_frame_images(c);
            return 0;
        }
        A.w = w, A.h = h;
    }
    // SMAA's intermediates are RGBA8 (RG8 would do, but storage RG8 needs shaderStorageImageExtendedFormats).
    if (smaa && !A.edge_img.img) {
        const VkImageUsageFlags use = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        if (!make_image(c, &A.edge_img, VK_FORMAT_R8G8B8A8_UNORM, w, h, use) ||
            !make_image(c, &A.weight_img, VK_FORMAT_R8G8B8A8_UNORM, w, h, use)) {
            free_image(c, &A.edge_img);
            free_image(c, &A.weight_img);
            return 0;
        }
    }
    return 1;
}

static void barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 ss,
                    VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = ss, .srcAccessMask = sa,
                               .dstStageMask = ds, .dstAccessMask = da, .oldLayout = from, .newLayout = to,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .image = img,
                               .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1,
                          .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

// SMAA's area (160x560 RG8) and search (64x16 R8) tables, uploaded by commands at the start of the command buffer
// that first needs them. The staging buffer stays until release.
static int make_tables(VkCtx *c, VkCommandBuffer cb) {
    const size_t area_bytes = sizeof smaa_area_tex, search_bytes = sizeof smaa_search_tex;
    if (!A.stage) {
        VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = area_bytes + search_bytes,
                                 .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST,
                                      .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                                               VMA_ALLOCATION_CREATE_MAPPED_BIT};
        VmaAllocationInfo info;
        if (vmaCreateBuffer(c->vma, &bi, &ai, &A.stage, &A.stage_alloc, &info) != VK_SUCCESS) {
            A.stage = VK_NULL_HANDLE;
            return 0;
        }
        memcpy(info.pMappedData, smaa_area_tex, area_bytes);
        memcpy((char *)info.pMappedData + area_bytes, smaa_search_tex, search_bytes);
        vmaFlushAllocation(c->vma, A.stage_alloc, 0, VK_WHOLE_SIZE);
    }
    const VkImageUsageFlags use = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (!make_image(c, &A.area, VK_FORMAT_R8G8_UNORM, SMAA_AREATEX_W, SMAA_AREATEX_H, use) ||
        !make_image(c, &A.search, VK_FORMAT_R8_UNORM, SMAA_SEARCHTEX_W, SMAA_SEARCHTEX_H, use)) {
        free_image(c, &A.area);
        free_image(c, &A.search);
        return 0;
    }
    const VkPipelineStageFlags2 XF = VK_PIPELINE_STAGE_2_TRANSFER_BIT, CS = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    VkImage img[2] = {A.area.img, A.search.img};
    for (int i = 0; i < 2; i++)
        barrier(cb, img[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, XF, 0, XF,
                VK_ACCESS_2_TRANSFER_WRITE_BIT);
    VkBufferImageCopy ca = {.bufferOffset = 0, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                            .imageExtent = {SMAA_AREATEX_W, SMAA_AREATEX_H, 1}};
    VkBufferImageCopy cs = {.bufferOffset = area_bytes, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                            .imageExtent = {SMAA_SEARCHTEX_W, SMAA_SEARCHTEX_H, 1}};
    vkCmdCopyBufferToImage(cb, A.stage, A.area.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &ca);
    vkCmdCopyBufferToImage(cb, A.stage, A.search.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cs);
    for (int i = 0; i < 2; i++)
        barrier(cb, img[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, XF,
                VK_ACCESS_2_TRANSFER_WRITE_BIT, CS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    A.tables = 1;
    return 1;
}

typedef struct {
    VkImageView view;
    VkImageLayout layout;
    VkSampler sampler;
} Tex;

// Pushes up to three sampled inputs (bindings 0..2) and the storage output (binding 3), binds the pipeline and sets
// the 32 bytes of constants.
static void bind_pass(VkCommandBuffer cb, VkPipeline p, const Tex *in, int n_in, VkImageView out, const void *pc) {
    VkDescriptorImageInfo ii[3], oi = {VK_NULL_HANDLE, out, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet w[4];
    for (int i = 0; i < n_in; i++) {
        ii[i] = (VkDescriptorImageInfo){in[i].sampler, in[i].view, in[i].layout};
        w[i] = (VkWriteDescriptorSet){.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = (uint32_t)i,
                                      .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                      .pImageInfo = &ii[i]};
    }
    w[n_in] = (VkWriteDescriptorSet){.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 3,
                                     .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                                     .pImageInfo = &oi};
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p);
    rec_push(A.push, cb, VK_PIPELINE_BIND_POINT_COMPUTE, A.layout, 0, (uint32_t)n_in + 1, w);
    vkCmdPushConstants(cb, A.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, 32, pc);
}

// One pass's output is read by the next pass of the same frame.
static void pass_done(VkCommandBuffer cb, VkImage written) {
    barrier(cb, written, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}

VkImage vk_aa_record(VkCommandBuffer cb, unsigned slot, VkImage src, VkFormat fmt, int sw, int sh, const int crop[4],
                     int *out_w, int *out_h) {
    int mode = aa_mode();
    if (mode == AA_OFF || !fmt || !src) return VK_NULL_HANDLE;
    int cx = crop[0], cy = crop[1], cw = crop[2], ch = crop[3];
    if (cw <= 0 || ch <= 0 || cx < 0 || cy < 0 || cx + cw > sw || cy + ch > sh) return VK_NULL_HANDLE;
    VkCtx *c = vk_ctx();
    if (!A.tried) init(c);
    if (!A.ok || !ensure_images(c, (uint32_t)cw, (uint32_t)ch, mode == AA_SMAA)) return VK_NULL_HANDLE;
    if (mode == AA_SMAA && !A.tables && !make_tables(c, cb)) {
        rt_log("vk: SMAA off: its lookup tables could not be made; FXAA instead");
        mode = AA_FXAA;
    }
    slot %= SLOTS;
    if (A.src_view[slot]) vkDestroyImageView(c->device, A.src_view[slot], NULL);
    VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = src,
                                .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = fmt,
                                .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vi, NULL, &A.src_view[slot]) != VK_SUCCESS) {
        A.src_view[slot] = VK_NULL_HANDLE;
        return VK_NULL_HANDLE;
    }
    if (!A.logged || (mode == AA_SMAA && !A.logged_smaa)) {
        A.logged = 1, A.logged_smaa |= mode == AA_SMAA;
        rt_log("vk: %s on the %dx%d picture", mode == AA_SMAA ? "SMAA" : "FXAA", cw, ch);
    }
    const VkPipelineStageFlags2 CS = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, XF = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    // the game's writes to the source become visible to the compute read; the earlier frame's reads of the
    // intermediates finish before this frame writes them (their old contents are not needed)
    barrier(cb, src, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            VK_ACCESS_2_MEMORY_WRITE_BIT, CS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    VkImage mid[4] = {A.in.img, A.out.img, mode == AA_SMAA ? A.edge_img.img : VK_NULL_HANDLE,
                      mode == AA_SMAA ? A.weight_img.img : VK_NULL_HANDLE};
    for (int i = 0; i < 4; i++)
        if (mid[i])
            barrier(cb, mid[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, CS | XF, 0, CS,
                    VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    const uint32_t gx = ((uint32_t)cw + 7) / 8, gy = ((uint32_t)ch + 7) / 8;
    const VkImageLayout G = VK_IMAGE_LAYOUT_GENERAL;

    // 1. the picture out of the game's image
    int32_t ext[8] = {cx, cy, cw, ch, 0, 0, 0, 0};
    Tex t0 = {A.src_view[slot], G, A.linear};
    bind_pass(cb, A.extract, &t0, 1, A.in.view, ext);
    vkCmdDispatch(cb, gx, gy, 1);
    // later submissions that write the game's image wait for this read
    barrier(cb, src, G, G, CS, 0, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
    pass_done(cb, A.in.img);

    if (mode == AA_FXAA) {
        // edge threshold, minimum threshold (both on luma 0..1), sub-pixel amount: the usual high-quality values
        float pc[8] = {(float)cw, (float)ch, 1.0f / (float)cw, 1.0f / (float)ch, 0.125f, 0.0312f, 0.75f, 0};
        Tex t = {A.in.view, G, A.linear};
        bind_pass(cb, A.fxaa, &t, 1, A.out.view, pc);
        vkCmdDispatch(cb, gx, gy, 1);
    } else {
        float pc[8] = {1.0f / (float)cw, 1.0f / (float)ch, (float)cw, (float)ch, 0, 0, 0, 0};
        Tex e = {A.in.view, G, A.linear};
        bind_pass(cb, A.edges, &e, 1, A.edge_img.view, pc);   // 2. edges
        vkCmdDispatch(cb, gx, gy, 1);
        pass_done(cb, A.edge_img.img);
        Tex w[3] = {{A.edge_img.view, G, A.linear},
                    {A.area.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, A.linear},
                    {A.search.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, A.nearest}};
        bind_pass(cb, A.weights, w, 3, A.weight_img.view, pc);   // 3. blending weights
        vkCmdDispatch(cb, gx, gy, 1);
        pass_done(cb, A.weight_img.img);
        Tex b[2] = {{A.in.view, G, A.linear}, {A.weight_img.view, G, A.linear}};
        bind_pass(cb, A.blend, b, 2, A.out.view, pc);   // 4. neighbourhood blending
        vkCmdDispatch(cb, gx, gy, 1);
    }
    // the result is read by the next stage of this present: EASU (compute) or the blit (transfer)
    barrier(cb, A.out.img, G, G, CS, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, CS | XF,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
    *out_w = cw, *out_h = ch;
    return A.out.img;
}

void vk_aa_release(void) {
    VkCtx *c = vk_ctx();
    if (!c || !A.tried) return;
    free_frame_images(c);
    free_image(c, &A.area);
    free_image(c, &A.search);
    if (A.stage) vmaDestroyBuffer(c->vma, A.stage, A.stage_alloc);
    for (int i = 0; i < SLOTS; i++)
        if (A.src_view[i]) vkDestroyImageView(c->device, A.src_view[i], NULL);
    VkPipeline p[5] = {A.extract, A.fxaa, A.edges, A.weights, A.blend};
    for (int i = 0; i < 5; i++)
        if (p[i]) vkDestroyPipeline(c->device, p[i], NULL);
    if (A.linear) vkDestroySampler(c->device, A.linear, NULL);
    if (A.nearest) vkDestroySampler(c->device, A.nearest, NULL);
    if (A.layout) vkDestroyPipelineLayout(c->device, A.layout, NULL);
    if (A.dsl) vkDestroyDescriptorSetLayout(c->device, A.dsl, NULL);
    memset(&A, 0, sizeof A);
}
