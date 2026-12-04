#include "nk_d3d12.h"

#include "nk_embedded_fonts.h"

#include "overdub/allocator.h"
#include "overdub/arena.h"

#include "globals.h"
#include "log.h"
#include "nk_font_runtime.h"
#include "nk_kb_text_shape.h"
#include "profiler.h"

#include "vendor_minhook.h"

#define INITGUID
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <initguid.h>

#define NK_RELEASE(TYPE, PTR) \
  do {                        \
    if (PTR) {                \
      TYPE##_Release(PTR);    \
      (PTR) = NULL;           \
    }                         \
  } while (0)

#define DXGI_SWAPCHAIN_PRESENT_VTIDX       (8)
#define DXGI_SWAPCHAIN_RESIZEBUFFERS_VTIDX (13)

typedef HRESULT(STDMETHODCALLTYPE *pfn_present_t)(IDXGISwapChain *, UINT, UINT);
typedef HRESULT(STDMETHODCALLTYPE *pfn_resize_buffers_t)(IDXGISwapChain *, UINT, UINT, UINT, DXGI_FORMAT, UINT);

static HRESULT STDMETHODCALLTYPE
present_hook(IDXGISwapChain *self, UINT sync_interval, UINT flags);
static HRESULT STDMETHODCALLTYPE
resize_buffers_hook(IDXGISwapChain *self, UINT count, UINT w, UINT h, DXGI_FORMAT fmt, UINT flags);

static pfn_present_t        g_present_real        = NULL;
static pfn_resize_buffers_t g_resize_buffers_real = NULL;

/* pre-compiled shader blobs */
#include "nk_d3d12_ps.h"
#include "nk_d3d12_vs.h"

/* glyph atlas */
#define NK_D3D12_ATLAS_SIZE   (2048)
#define NK_D3D12_ATLAS_GLYPHS (8192)

typedef struct nk_d3d12_frame_s nk_d3d12_frame_t;
struct nk_d3d12_frame_s {
  ID3D12CommandAllocator     *cmd_alloc;
  ID3D12Resource             *back_buffer; // ref from swap chain
  D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle;
  uint64_t                    fence_value;
};

struct nk_d3d12_state {
  arena_t     arena;
  allocator_t backing;
  bool        init_failed;
  bool        context_inited;
  bool        gpu_work_pending;

  void *cmd_buf;
  void *nk_mem;
  void *text_temporary_mem;
  void *kb_context_mem;

  /* D3D12 objects */
  ID3D12Device              *device;
  ID3D12CommandQueue        *cmd_queue;
  IDXGISwapChain3           *swap_chain;
  ID3D12GraphicsCommandList *cmd_list;
  ID3D12RootSignature       *root_sig;
  ID3D12PipelineState       *pso;
  ID3D12Fence               *fence;
  HANDLE                     fence_event;
  uint64_t                   fence_counter;

  /* descriptor heaps */
  ID3D12DescriptorHeap *rtv_heap; // render target views
  ID3D12DescriptorHeap *srv_heap; // shader resource views (font atlas)
  UINT                  rtv_increment;

  /* per-frame resources */
  nk_d3d12_frame_t frames[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];
  UINT             num_back_buffers;

  /* upload buffers (vertex + index) */
  ID3D12Resource *vb_upload[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];
  ID3D12Resource *ib_upload[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];
  void           *vb_mapped[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];
  void           *ib_mapped[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];

  /* constant buffer (projection matrix) - one per back buffer */
  ID3D12Resource *cb_upload[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];
  void           *cb_mapped[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];

  /* font atlas texture */
  ID3D12Resource *font_texture;
  ID3D12Resource *font_upload[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];
  void           *font_upload_mapped[CONFIG_NK_D3D12_MAX_BACK_BUFFERS];

  D3D12_PLACED_SUBRESOURCE_FOOTPRINT font_footprint;
  UINT                               font_num_rows;
  UINT64                             font_row_bytes;
  nk_byte                           *font_pixels; // copy of the atlas pixels for the render thread
  int                                font_atlas_width;
  int                                font_atlas_height;
  volatile LONG                      font_texture_dirty;

  /* nuklear */
  struct nk_context         nk_ctx;
  struct nk_buffer          nk_cmds; // command buffer for nk_convert
  struct nk_runtime_fonts   fonts;
  struct nk_font           *font_faces[NK_RUNTIME_FONT_CAPACITY];
  int                       font_count;

  void *mapped_fonts[NK_RUNTIME_FONT_CAPACITY];
  int   mapped_font_count;

  kbts_shape_context         *kb_context;
  kbts_font                   kb_font_data[NK_RUNTIME_FONT_CAPACITY];
  kbts_font                  *kb_fonts[NK_RUNTIME_FONT_CAPACITY];
  struct nk_buffer            text_temporary;
  struct nk_kb_text_backend   kb_backend;
  struct nk_text_backend      text_backend;

  /* double-buffered snapshots */
  nk_d3d12_snapshot_t snap[2];
  volatile LONG       snap_read_idx;  // render thread reads this
  int                 snap_write_idx; // game thread's private write slot

  struct nk_draw_null_texture null_tex;

  unsigned int width;
  unsigned int height;
  bool         inited;
};

static struct nk_d3d12_state *g_nk           = NULL;
static SRWLOCK                g_nk_font_lock = SRWLOCK_INIT;

static void
nk_d3d12_kb_allocator(void *data, kbts_allocator_op *op)
{
  if (op->Kind == KBTS_ALLOCATOR_OP_KIND_ALLOCATE) {
    allocator_t *alloc = (allocator_t *)data;
    op->Allocate.Pointer = allocator_alloc(*alloc, op->Allocate.Size, 16);
  }
}

static bool
nk_d3d12_wait_for_fence(uint64_t value)
{
  if (!g_nk->fence || !g_nk->fence_event) {
    return false;
  }

  uint64_t completed = ID3D12Fence_GetCompletedValue(g_nk->fence);
  if (completed == UINT64_MAX) {
    LOG_ERROR("D3D12 device removed");
    return false;
  }

  if (completed >= value) {
    return true;
  }

  HRESULT hr = ID3D12Fence_SetEventOnCompletion(g_nk->fence, value, g_nk->fence_event);
  if (FAILED(hr)) {
    LOG_ERROR("SetEventOnCompletion: 0x%08lX", hr);
    return false;
  }

  DWORD result = WaitForSingleObject(g_nk->fence_event, INFINITE);
  if (result != WAIT_OBJECT_0) {
    LOG_ERROR("D3D12 fence wait failed: %lu", result);
    return false;
  }

  completed = ID3D12Fence_GetCompletedValue(g_nk->fence);

  return completed != UINT64_MAX && completed >= value;
}

static bool
nk_d3d12_wait_idle(void)
{
  if (!g_nk->cmd_queue || !g_nk->fence || !g_nk->fence_event) {
    return false;
  }

  uint64_t value = ++g_nk->fence_counter;

  HRESULT hr = ID3D12CommandQueue_Signal(g_nk->cmd_queue, g_nk->fence, value);
  if (FAILED(hr)) {
    LOG_ERROR("CommandQueue::Signal: 0x%08lX", hr);
    return false;
  }

  return nk_d3d12_wait_for_fence(value);
}

static HRESULT
nk_d3d12_create_upload_buffer(ID3D12Resource **out, void **mapped, uint64_t size)
{
  ID3D12Resource *resource = NULL;
  void           *memory   = NULL;

  D3D12_HEAP_PROPERTIES heap_props = {
    .Type = D3D12_HEAP_TYPE_UPLOAD,
  };

  D3D12_RESOURCE_DESC desc = {
    .Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER,
    .Width            = size,
    .Height           = 1,
    .DepthOrArraySize = 1,
    .MipLevels        = 1,
    .SampleDesc.Count = 1,
    .Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
  };

  HRESULT hr = ID3D12Device_CreateCommittedResource(
    g_nk->device,
    &heap_props,
    D3D12_HEAP_FLAG_NONE,
    &desc,
    D3D12_RESOURCE_STATE_GENERIC_READ,
    NULL,
    &IID_ID3D12Resource,
    (void **)&resource
  );

  if (FAILED(hr)) {
    return hr;
  }

  if (mapped) {
    D3D12_RANGE range = {0};

    hr = ID3D12Resource_Map(resource, 0, &range, &memory);
    if (FAILED(hr)) {
      ID3D12Resource_Release(resource);
      return hr;
    }
  }

  *out = resource;

  if (mapped) {
    *mapped = memory;
  }

  return S_OK;
}

static void
nk_d3d12_release_upload_buffer(ID3D12Resource **resource, void **mapped)
{
  if (*resource) {
    if (mapped && *mapped) {
      ID3D12Resource_Unmap(*resource, 0, NULL);
    }

    ID3D12Resource_Release(*resource);
    *resource = NULL;
  }

  if (mapped) {
    *mapped = NULL;
  }
}

static bool
nk_d3d12_create_root_sig(void)
{
  /*
   * root signature layout:
   *   [0] CBV              - inline root CBV for the projection matrix (register b0)
   *   [1] descriptor table - 1 SRV for font atlas (register t0)
   *   static sampler       - bilinear wrap (register s0)
   */

  D3D12_DESCRIPTOR_RANGE srv_range = {
    .RangeType          = D3D12_DESCRIPTOR_RANGE_TYPE_SRV,
    .NumDescriptors     = 1,
    .BaseShaderRegister = 0, // t0
  };

  D3D12_ROOT_PARAMETER params[2] = {
    /* param 0: inline CBV (constant buffer view, no descriptor needed) */
    [0] = {
      .ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV,
      .Descriptor.ShaderRegister = 0, // b0
      .ShaderVisibility          = D3D12_SHADER_VISIBILITY_VERTEX,
    },
    /* param 1: descriptor table with 1 SRV */
    [1] = {
      .ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
      .DescriptorTable.NumDescriptorRanges = 1,
      .DescriptorTable.pDescriptorRanges   = &srv_range,
      .ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL,
    },
  };

  D3D12_STATIC_SAMPLER_DESC sampler = {
    .Filter           = D3D12_FILTER_MIN_MAG_MIP_POINT, // D3D12_FILTER_MIN_MAG_MIP_LINEAR,
    .AddressU         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
    .AddressV         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
    .AddressW         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
    .MaxLOD           = D3D12_FLOAT32_MAX,
    .ShaderRegister   = 0, // s0
    .ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL,
  };

  D3D12_ROOT_SIGNATURE_DESC root_desc = {
    .NumParameters     = COUNTOF(params),
    .pParameters       = params,
    .NumStaticSamplers = 1,
    .pStaticSamplers   = &sampler,
    .Flags             = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT |
                         D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
                         D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
                         D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS,
  };

  ID3DBlob *sig_blob   = NULL;
  ID3DBlob *error_blob = NULL;
  HRESULT   hr         = D3D12SerializeRootSignature(&root_desc, D3D_ROOT_SIGNATURE_VERSION_1, &sig_blob, &error_blob);
  if (FAILED(hr)) {
    if (error_blob) {
      ID3D10Blob_Release(error_blob);
    }
    return false;
  }

  hr = ID3D12Device_CreateRootSignature(g_nk->device,
                                        0,
                                        ID3D10Blob_GetBufferPointer(sig_blob),
                                        ID3D10Blob_GetBufferSize(sig_blob),
                                        &IID_ID3D12RootSignature,
                                        (void **)&g_nk->root_sig);

  ID3D10Blob_Release(sig_blob);
  if (error_blob) {
    ID3D10Blob_Release(error_blob);
  }
  return SUCCEEDED(hr);
}

static bool
nk_d3d12_create_pso(DXGI_FORMAT rtv_format)
{
  D3D12_INPUT_ELEMENT_DESC input_layout[] = {
    {
      .SemanticName      = "POSITION",
      .Format            = DXGI_FORMAT_R32G32_FLOAT,
      .AlignedByteOffset = offsetof(nk_d3d12_vertex_t, pos),
      .InputSlotClass    = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
    },
    {
      .SemanticName      = "TEXCOORD",
      .Format            = DXGI_FORMAT_R32G32_FLOAT,
      .AlignedByteOffset = offsetof(nk_d3d12_vertex_t, uv),
      .InputSlotClass    = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
    },
    {
      .SemanticName      = "COLOR",
      .Format            = DXGI_FORMAT_R8G8B8A8_UNORM,
      .AlignedByteOffset = offsetof(nk_d3d12_vertex_t, col),
      .InputSlotClass    = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
    },
  };

  D3D12_GRAPHICS_PIPELINE_STATE_DESC pso_desc = {
    .pRootSignature = g_nk->root_sig,
    .VS =
      {
        .pShaderBytecode = nk_d3d12_vs_data,
        .BytecodeLength  = sizeof(nk_d3d12_vs_data),
      },
    .PS =
      {
        .pShaderBytecode = nk_d3d12_ps_data,
        .BytecodeLength  = sizeof(nk_d3d12_ps_data),
      },
    .InputLayout =
      {
        .pInputElementDescs = input_layout,
        .NumElements        = COUNTOF(input_layout),
      },
    .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
    .NumRenderTargets      = 1,
    .RTVFormats            = {rtv_format},
    .SampleDesc.Count      = 1,
    .SampleMask            = UINT_MAX,
    .RasterizerState =
      {
        .FillMode = D3D12_FILL_MODE_SOLID,
        .CullMode = D3D12_CULL_MODE_NONE, // UI: no culling
      },
    .DepthStencilState =
      {
        .DepthEnable = FALSE,
      },
    .BlendState.RenderTarget[0] =
      {
        .BlendEnable           = TRUE,
        .SrcBlend              = D3D12_BLEND_SRC_ALPHA,
        .DestBlend             = D3D12_BLEND_INV_SRC_ALPHA,
        .BlendOp               = D3D12_BLEND_OP_ADD,
        .SrcBlendAlpha         = D3D12_BLEND_ONE,
        .DestBlendAlpha        = D3D12_BLEND_INV_SRC_ALPHA,
        .BlendOpAlpha          = D3D12_BLEND_OP_ADD,
        .RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL,
      },
  };

  HRESULT hr = ID3D12Device_CreateGraphicsPipelineState(g_nk->device, &pso_desc, &IID_ID3D12PipelineState, (void **)&g_nk->pso);
  return SUCCEEDED(hr);
}

/* game thread, after nk_convert */
static void
nk_d3d12_sync_font_atlas(void)
{
  struct nk_glyph_atlas *atlas = &g_nk->fonts.atlas;
  int                    x, y, w, h;

  if (!g_nk->font_pixels || !nk_glyph_atlas_dirty(atlas, &x, &y, &w, &h)) {
    return;
  }

  AcquireSRWLockExclusive(&g_nk_font_lock);

  for (int row = y; row < y + h; ++row) {
    uint64_t offset = ((uint64_t)row * atlas->width + (uint64_t)x) * 4;

    mem_copy(g_nk->font_pixels + offset, atlas->pixels + offset, (uint64_t)w * 4);
  }

  ReleaseSRWLockExclusive(&g_nk_font_lock);

  nk_glyph_atlas_clean(atlas);
  InterlockedExchange(&g_nk->font_texture_dirty, 1);
}

static bool
nk_d3d12_upload_font_atlas(const void *rgba_data, int atlas_w, int atlas_h)
{
  g_nk->font_atlas_width  = atlas_w;
  g_nk->font_atlas_height = atlas_h;
  g_nk->font_pixels       = allocator_alloc_zero(g_nk->backing, (uint64_t)atlas_w * atlas_h * 4, 16);

  if (!g_nk->font_pixels) {
    return false;
  }

  mem_copy(g_nk->font_pixels, (void *)rgba_data, (uint64_t)atlas_w * atlas_h * 4);

  D3D12_HEAP_PROPERTIES default_heap = {
    .Type = D3D12_HEAP_TYPE_DEFAULT,
  };

  D3D12_RESOURCE_DESC tex_desc = {
    .Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
    .Width            = (uint64_t)atlas_w,
    .Height           = (UINT)g_nk->font_atlas_height,
    .DepthOrArraySize = 1,
    .MipLevels        = 1,
    .Format           = DXGI_FORMAT_R8G8B8A8_UNORM,
    .SampleDesc.Count = 1,
    .Layout           = D3D12_TEXTURE_LAYOUT_UNKNOWN,
  };

  HRESULT hr = ID3D12Device_CreateCommittedResource(g_nk->device,
                                                    &default_heap,
                                                    D3D12_HEAP_FLAG_NONE,
                                                    &tex_desc,
                                                    D3D12_RESOURCE_STATE_COPY_DEST,
                                                    NULL,
                                                    &IID_ID3D12Resource,
                                                    (void **)&g_nk->font_texture);
  if (FAILED(hr)) {
    return false;
  }

  UINT64 total_size;
  ID3D12Device_GetCopyableFootprints(g_nk->device,
                                     &tex_desc,
                                     0,
                                     1,
                                     0,
                                     &g_nk->font_footprint,
                                     &g_nk->font_num_rows,
                                     &g_nk->font_row_bytes,
                                     &total_size);

  for (UINT i = 0; i < g_nk->num_back_buffers; ++i) {
    hr = nk_d3d12_create_upload_buffer(&g_nk->font_upload[i], &g_nk->font_upload_mapped[i], total_size);
    if (FAILED(hr)) {
      return false;
    }
  }

  uint64_t src_pitch = (uint64_t)atlas_w * 4;
  uint64_t dst_pitch = g_nk->font_footprint.Footprint.RowPitch;
  for (UINT y = 0; y < g_nk->font_num_rows; ++y) {
    mem_copy((nk_byte *)g_nk->font_upload_mapped[0] + g_nk->font_footprint.Offset + (uint64_t)y * dst_pitch,
             g_nk->font_pixels + (uint64_t)y * src_pitch,
             g_nk->font_row_bytes);
  }

  D3D12_TEXTURE_COPY_LOCATION dst = {
    .pResource        = g_nk->font_texture,
    .Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
    .SubresourceIndex = 0,
  };

  D3D12_TEXTURE_COPY_LOCATION src = {
    .pResource       = g_nk->font_upload[0],
    .Type            = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,
    .PlacedFootprint = g_nk->font_footprint,
  };

  nk_d3d12_frame_t *upload_frame = &g_nk->frames[0];

  hr = ID3D12CommandAllocator_Reset(upload_frame->cmd_alloc);
  if (FAILED(hr)) {
    return false;
  }

  hr = ID3D12GraphicsCommandList_Reset(g_nk->cmd_list, upload_frame->cmd_alloc, NULL);
  if (FAILED(hr)) {
    return false;
  }

  ID3D12GraphicsCommandList_CopyTextureRegion(g_nk->cmd_list, &dst, 0, 0, 0, &src, NULL);

  D3D12_RESOURCE_BARRIER barrier = {
    .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
    .Transition =
      {
        .pResource   = g_nk->font_texture,
        .StateBefore = D3D12_RESOURCE_STATE_COPY_DEST,
        .StateAfter  = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
        .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
      },
  };

  ID3D12GraphicsCommandList_ResourceBarrier(g_nk->cmd_list, 1, &barrier);
  hr = ID3D12GraphicsCommandList_Close(g_nk->cmd_list);
  if (FAILED(hr)) {
    return false;
  }

  ID3D12CommandList *lists[] = {
    (ID3D12CommandList *)g_nk->cmd_list,
  };

  g_nk->gpu_work_pending = true;
  {
    ID3D12CommandQueue_ExecuteCommandLists(g_nk->cmd_queue, 1, lists);
    if (!nk_d3d12_wait_idle()) {
      LOG_ERROR("Failed to synchronize font atlas upload");
      return false;
    }
  }
  g_nk->gpu_work_pending = false;

  g_nk->fence_counter += 1;
  ID3D12CommandQueue_Signal(g_nk->cmd_queue, g_nk->fence, g_nk->fence_counter);
  nk_d3d12_wait_for_fence(g_nk->fence_counter);

  D3D12_SHADER_RESOURCE_VIEW_DESC srv_desc = {
    .Format                  = DXGI_FORMAT_R8G8B8A8_UNORM,
    .ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D,
    .Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
    .Texture2D.MipLevels     = 1,
  };

  D3D12_CPU_DESCRIPTOR_HANDLE srv_cpu;
  g_nk->srv_heap->lpVtbl->GetCPUDescriptorHandleForHeapStart(g_nk->srv_heap, &srv_cpu);
  ID3D12Device_CreateShaderResourceView(g_nk->device, g_nk->font_texture, &srv_desc, srv_cpu);

  return true;
}

static bool
nk_d3d12_create_rtvs(void)
{
  DXGI_SWAP_CHAIN_DESC1 sc_desc;
  IDXGISwapChain3_GetDesc1(g_nk->swap_chain, &sc_desc);
  g_nk->num_back_buffers = CLAMP_TOP(sc_desc.BufferCount, CONFIG_NK_D3D12_MAX_BACK_BUFFERS);

  D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle;
  g_nk->rtv_heap->lpVtbl->GetCPUDescriptorHandleForHeapStart(g_nk->rtv_heap, &rtv_handle);

  for (UINT i = 0; i < g_nk->num_back_buffers; ++i) {
    HRESULT hr = IDXGISwapChain3_GetBuffer(g_nk->swap_chain, i, &IID_ID3D12Resource, (void **)&g_nk->frames[i].back_buffer);
    if (FAILED(hr)) {
      return false;
    }

    ID3D12Device_CreateRenderTargetView(g_nk->device, g_nk->frames[i].back_buffer, NULL, rtv_handle);
    g_nk->frames[i].rtv_handle = rtv_handle;
    rtv_handle.ptr            += g_nk->rtv_increment;
  }
  return true;
}

static void
nk_d3d12_release_rtvs(void)
{
  for (UINT i = 0; i < g_nk->num_back_buffers; ++i) {
    if (g_nk->frames[i].back_buffer) {
      ID3D12Resource_Release(g_nk->frames[i].back_buffer);
      g_nk->frames[i].back_buffer = NULL;
    }
  }
}

void
nk_d3d12_preinit(allocator_t perm)
{
  g_nk = ALLOCATOR_ALLOC_ZERO(perm, struct nk_d3d12_state);
  MASSERT(g_nk != NULL, "failed to allocate renderer state");

  g_nk->arena = arena_new_dynamic(1 * GB, 64 * KB);
  MASSERT(g_nk->arena.backing != NULL, "failed to create renderer arena");

  g_nk->backing = arena_allocator(&g_nk->arena);
  g_nk->cmd_buf = allocator_alloc(g_nk->backing, CONFIG_NK_CMD_BUF_SIZE, 16);
  MASSERT(g_nk->cmd_buf != NULL, "nuklear command buffer: failed to allocate %llu bytes", CONFIG_NK_CMD_BUF_SIZE);

  g_nk->nk_mem = allocator_alloc(g_nk->backing, CONFIG_NK_INTERNAL_STATE_SIZE, 16);
  MASSERT(g_nk->nk_mem != NULL, "nuklear internal state: failed to allocate %llu bytes", CONFIG_NK_INTERNAL_STATE_SIZE);

  g_nk->text_temporary_mem = allocator_alloc(g_nk->backing, CONFIG_NK_TEXT_TEMPORARY_SIZE, 16);
  MASSERT(g_nk->text_temporary_mem != NULL, "nuklear text temporary buffer: failed to allocate %llu bytes", CONFIG_NK_TEXT_TEMPORARY_SIZE);

  g_nk->kb_context_mem = allocator_alloc(g_nk->backing, CONFIG_NK_KB_CONTEXT_SIZE, 16);
  MASSERT(g_nk->kb_context_mem != NULL, "kb_text_shape context: failed to allocate %llu bytes", CONFIG_NK_KB_CONTEXT_SIZE);

  for (int i = 0; i < 2; ++i) {
    nk_d3d12_snapshot_t *s = &g_nk->snap[i];

    s->vertices = ALLOCATOR_ALLOC_ARRAY(g_nk->backing, nk_d3d12_vertex_t, CONFIG_NK_D3D12_MAX_VERTICES);
    MASSERT(s->vertices != NULL, "vertices[%d]: failed to allocate %llu bytes", i, CONFIG_NK_D3D12_MAX_VERTICES * sizeof(nk_d3d12_vertex_t));

    s->indices = ALLOCATOR_ALLOC_ARRAY(g_nk->backing, nk_draw_index, CONFIG_NK_D3D12_MAX_INDICES);
    MASSERT(s->indices != NULL, "indices[%d]: failed to allocate %llu bytes", i, CONFIG_NK_D3D12_MAX_INDICES * sizeof(nk_draw_index));

    s->commands = ALLOCATOR_ALLOC_ARRAY(g_nk->backing, nk_d3d12_draw_cmd_t, CONFIG_NK_D3D12_MAX_DRAW_CMDS);
    MASSERT(s->commands != NULL, "commands[%d]: failed to allocate %llu bytes", i, CONFIG_NK_D3D12_MAX_DRAW_CMDS * sizeof(nk_d3d12_draw_cmd_t));

    s->vertex_count  = 0;
    s->index_count   = 0;
    s->command_count = 0;
    s->viewport_w    = 0;
    s->viewport_h    = 0;
  }
}

static bool
nk_d3d12_embedded_font(struct nk_runtime_font_source *source, const void *data, uint64_t size, enum nk_runtime_font_style style)
{
  void *copy = allocator_alloc(g_nk->backing, size, 16);
  if (!copy) {
    return false;
  }

  mem_copy(copy, (void *)data, size);

  *source = (struct nk_runtime_font_source){
    .ttf      = copy,
    .ttf_size = size,
    .style    = style,
  };

  return true;
}

static bool
nk_d3d12_init_impl(IDXGISwapChain *swap)
{
  if (g_nk->inited) {
    return true;
  }

  if (!g_nk->cmd_queue) {
    return false;
  }

  HRESULT hr;

  hr = IDXGISwapChain_GetDevice(swap, &IID_ID3D12Device, (void **)&g_nk->device);
  if (FAILED(hr)) {
    LOG_ERROR("%d: IDXGISwapChain_GetDevice: 0x%08lX", __LINE__, hr);
    return false;
  }

  hr = IDXGISwapChain_QueryInterface(swap, &IID_IDXGISwapChain3, (void **)&g_nk->swap_chain);
  if (FAILED(hr)) {
    LOG_ERROR("%d: IDXGISwapChain_QueryInterface: 0x%08lX", __LINE__, hr);
    return false;
  }

  DXGI_SWAP_CHAIN_DESC desc;
  IDXGISwapChain_GetDesc(swap, &desc);
  globals.hwnd = (uint64_t)desc.OutputWindow;
  g_nk->width  = desc.BufferDesc.Width;
  g_nk->height = desc.BufferDesc.Height;

  /* descriptor heaps */
  D3D12_DESCRIPTOR_HEAP_DESC rtv_heap_desc = {
    .Type           = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
    .NumDescriptors = CONFIG_NK_D3D12_MAX_BACK_BUFFERS,
  };

  hr = ID3D12Device_CreateDescriptorHeap(g_nk->device, &rtv_heap_desc, &IID_ID3D12DescriptorHeap, (void **)&g_nk->rtv_heap);
  if (FAILED(hr)) {
    LOG_ERROR("%d: ID3D12Device_CreateDescriptorHeap: 0x%08lX", __LINE__, hr);
    return false;
  }

  g_nk->rtv_increment = ID3D12Device_GetDescriptorHandleIncrementSize(g_nk->device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

  D3D12_DESCRIPTOR_HEAP_DESC srv_heap_desc = {
    .Type           = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
    .NumDescriptors = 1, // just the font atlas
    .Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
  };

  hr = ID3D12Device_CreateDescriptorHeap(g_nk->device, &srv_heap_desc, &IID_ID3D12DescriptorHeap, (void **)&g_nk->srv_heap);
  if (FAILED(hr)) {
    LOG_ERROR("%d: ID3D12Device_CreateDescriptorHeap: 0x%08lX", __LINE__, hr);
    return false;
  }

  /* fence */
  hr = ID3D12Device_CreateFence(g_nk->device, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void **)&g_nk->fence);

  if (FAILED(hr)) {
    LOG_ERROR("%d: ID3D12Device_CreateFence: 0x%08lX", __LINE__, hr);
    return false;
  }

  g_nk->fence_event = CreateEventA(NULL, FALSE, FALSE, NULL);
  if (!g_nk->fence_event) {
    LOG_ERROR("CreateEventA failed: %lu", GetLastError());
    return false;
  }

  g_nk->fence_counter = 0;

  /* per-frame command allocators */
  DXGI_SWAP_CHAIN_DESC1 sc_desc;
  IDXGISwapChain3_GetDesc1(g_nk->swap_chain, &sc_desc);
  g_nk->num_back_buffers = CLAMP_TOP(sc_desc.BufferCount, CONFIG_NK_D3D12_MAX_BACK_BUFFERS);
  for (UINT i = 0; i < g_nk->num_back_buffers; ++i) {
    hr = ID3D12Device_CreateCommandAllocator(
      g_nk->device, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator, (void **)&g_nk->frames[i].cmd_alloc);

    if (FAILED(hr)) {
      LOG_ERROR("%d: ID3D12Device_CreateCommandAllocator[%d]: 0x%08lX", __LINE__, i, hr);
      return false;
    }
  }

  /* command list (re-used across frames by resetting) */
  hr = ID3D12Device_CreateCommandList(g_nk->device,
                                      0,
                                      D3D12_COMMAND_LIST_TYPE_DIRECT,
                                      g_nk->frames[0].cmd_alloc,
                                      NULL,
                                      &IID_ID3D12GraphicsCommandList,
                                      (void **)&g_nk->cmd_list);

  if (FAILED(hr)) {
    LOG_ERROR("%d: ID3D12Device_CreateCommandList: 0x%08lX", __LINE__, hr);
    return false;
  }
  ID3D12GraphicsCommandList_Close(g_nk->cmd_list); // start in closed state

  /* RTVs */
  if (!nk_d3d12_create_rtvs()) {
    LOG_ERROR("%d: nk_d3d12_create_rtvs", __LINE__);
    return false;
  }

  /* upload buffers (VB + IB + CB per back buffer) */
  uint64_t vb_size = CONFIG_NK_D3D12_MAX_VERTICES * sizeof(nk_d3d12_vertex_t);
  uint64_t ib_size = CONFIG_NK_D3D12_MAX_INDICES * sizeof(nk_draw_index);
  uint64_t cb_size = ALIGN_UP(sizeof(float) * 16, 256); // D3D12 CBV alignment = 256

  for (UINT i = 0; i < g_nk->num_back_buffers; ++i) {
    hr = nk_d3d12_create_upload_buffer(&g_nk->vb_upload[i], &g_nk->vb_mapped[i], vb_size);
    if (FAILED(hr)) {
      LOG_ERROR("%d: nk_d3d12_create_upload_buffer[v%d]: 0x%08lX", __LINE__, i, hr);
      return false;
    }

    hr = nk_d3d12_create_upload_buffer(&g_nk->ib_upload[i], &g_nk->ib_mapped[i], ib_size);
    if (FAILED(hr)) {
      LOG_ERROR("%d: nk_d3d12_create_upload_buffer[i%d]: 0x%08lX", __LINE__, i, hr);
      return false;
    }

    hr = nk_d3d12_create_upload_buffer(&g_nk->cb_upload[i], &g_nk->cb_mapped[i], cb_size);
    if (FAILED(hr)) {
      LOG_ERROR("%d: nk_d3d12_create_upload_buffer[c%d]: 0x%08lX", __LINE__, i, hr);
      return false;
    }
  }

  /* root signature + PSO */
  if (!nk_d3d12_create_root_sig()) {
    LOG_ERROR("%d: nk_d3d12_create_root_sig failed", __LINE__);
    return false;
  }

  if (!nk_d3d12_create_pso(sc_desc.Format)) {
    LOG_ERROR("%d: nk_d3d12_create_pso failed", __LINE__);
    return false;
  }

  static const struct {
    const uint8_t             *data;
    uint64_t                   size;
    enum nk_runtime_font_style style;
  } embedded_fonts[] = {
    {nk_font_regular,     sizeof(nk_font_regular),     NK_RUNTIME_FONT_REGULAR    },
    {nk_font_bold,        sizeof(nk_font_bold),        NK_RUNTIME_FONT_BOLD       },
    {nk_font_italic,      sizeof(nk_font_italic),      NK_RUNTIME_FONT_ITALIC     },
    {nk_font_bold_italic, sizeof(nk_font_bold_italic), NK_RUNTIME_FONT_BOLD_ITALIC},
  };

  static const char *system_fonts[] = {
    "segoeui.ttf",
    "seguisym.ttf",
  };

  struct nk_runtime_font_source font_sources[NK_RUNTIME_FONT_CAPACITY];

  int font_source_count = 0;

  for (int i = 0; i < COUNTOF(embedded_fonts); ++i) {
    if (!nk_d3d12_embedded_font(&font_sources[font_source_count], embedded_fonts[i].data, embedded_fonts[i].size, embedded_fonts[i].style)) {
      LOG_ERROR("Failed to allocate embedded font data");
      return false;
    }
    font_source_count += 1;
  }

  for (int i = 0; i < COUNTOF(system_fonts) && font_source_count < NK_RUNTIME_FONT_CAPACITY; ++i) {
    if (nk_runtime_font_source_system(&font_sources[font_source_count], g_nk->backing, system_fonts[i], NK_RUNTIME_FONT_FALLBACK)) {
      font_source_count += 1;
    }
  }

  /* Japanese, Korean and Chinese; Japanese comes first, so kanji use it */
  static const struct {
    const char *name;
    bool        japanese; // only one of these is loaded
  } script_fonts[] = {
    {"YuGothM.ttc",  true },
    {"meiryo.ttc",   true },
    {"msgothic.ttc", true },
    {"malgun.ttf",   false},
    {"msyh.ttc",     false},
  };

  bool has_japanese = false;
  for (int i = 0; i < COUNTOF(script_fonts) && font_source_count < NK_RUNTIME_FONT_CAPACITY; ++i) {
    if (script_fonts[i].japanese && has_japanese) {
      continue;
    }

    if (nk_runtime_font_source_system_mapped(&font_sources[font_source_count], script_fonts[i].name, NK_RUNTIME_FONT_FALLBACK)) {
      g_nk->mapped_fonts[g_nk->mapped_font_count++] = font_sources[font_source_count].ttf;

      font_source_count += 1;
      has_japanese       = has_japanese || script_fonts[i].japanese;
    }
  }

  if (!nk_runtime_fonts_init(&g_nk->fonts, g_nk->backing, font_sources, font_source_count, CONFIG_NK_FONT_SIZE, NK_D3D12_ATLAS_SIZE, NK_D3D12_ATLAS_SIZE, NK_D3D12_ATLAS_GLYPHS)) {
    LOG_ERROR("Failed to initialize runtime fonts");
    return false;
  }

  LOG_DEBUG("Runtime fonts: initialized %d/%d faces", g_nk->fonts.face_count, font_source_count);

  for (int i = 0; i < g_nk->fonts.face_count; ++i) {
    const struct nk_runtime_font_face *face = &g_nk->fonts.faces[i];

    LOG_DEBUG("Font[%d]: style=%d, size=%llu bytes", i, (int)face->style, (uint64_t)face->ttf_size);
  }

  if (!nk_d3d12_upload_font_atlas(g_nk->fonts.atlas.pixels, g_nk->fonts.atlas.width, g_nk->fonts.atlas.height)) {
    LOG_ERROR("%d: failed to upload font atlas", __LINE__);
    return false;
  }

  nk_glyph_atlas_set_texture(&g_nk->fonts.atlas, nk_handle_ptr(g_nk->font_texture));
  nk_glyph_atlas_clean(&g_nk->fonts.atlas);
  g_nk->null_tex = g_nk->fonts.atlas.null;

  g_nk->font_count = g_nk->fonts.face_count;
  for (int i = 0; i < g_nk->font_count; ++i) {
    g_nk->font_faces[i] = &g_nk->fonts.faces[i].font;
  }

  /* Nuklear context */

  ASSERT(g_nk->cmd_buf != NULL);
  ASSERT(g_nk->nk_mem != NULL);

  nk_buffer_init_fixed(&g_nk->nk_cmds, g_nk->cmd_buf, CONFIG_NK_CMD_BUF_SIZE);
  if (!nk_init_fixed(&g_nk->nk_ctx, g_nk->nk_mem, CONFIG_NK_INTERNAL_STATE_SIZE, NULL)) {
    LOG_ERROR("%d: nk_init_fixed failed", __LINE__);
    return false;
  }
  g_nk->context_inited = true;

  if (!nk_text_memory_init_fixed(&g_nk->nk_ctx, CONFIG_NK_TEXT_CACHE_SIZE)) {
    LOG_ERROR("%d: nk_text_memory_init_fixed failed", __LINE__);
    return false;
  }

  g_nk->kb_context = kbts_PlaceShapeContextFixedMemory(g_nk->kb_context_mem, CONFIG_NK_KB_CONTEXT_SIZE);
  for (int i = 0; i < g_nk->font_count; ++i) {
    struct nk_runtime_font_face *face = &g_nk->fonts.faces[i];
    g_nk->kb_font_data[i]          = kbts_FontFromMemory(face->ttf, (int)face->ttf_size, 0, nk_d3d12_kb_allocator, &g_nk->backing);
    g_nk->kb_font_data[i].UserData = &face->font.handle;
    g_nk->kb_fonts[i]              = &g_nk->kb_font_data[i];
  }
  if (!g_nk->kb_context) {
    LOG_ERROR("%d: failed to initialize kb_text_shape", __LINE__);
    return false;
  }

  nk_buffer_init_fixed(&g_nk->text_temporary, g_nk->text_temporary_mem, CONFIG_NK_TEXT_TEMPORARY_SIZE);
  g_nk->kb_backend.context        = g_nk->kb_context;
  g_nk->kb_backend.fonts          = g_nk->kb_fonts;
  g_nk->kb_backend.temporary      = &g_nk->text_temporary;
  g_nk->kb_backend.num_fonts      = g_nk->font_count;
  g_nk->text_backend.userdata.ptr = &g_nk->kb_backend;
  g_nk->text_backend.build        = nk_kb_text_shape_build;
  g_nk->text_backend.temporary    = &g_nk->text_temporary;
  nk_text_backend_set(&g_nk->nk_ctx, &g_nk->text_backend);
  nk_style_set_font(&g_nk->nk_ctx, &g_nk->font_faces[0]->handle);

  ui_manager_init(&globals.ui_manager, &g_nk->nk_ctx, g_nk->font_faces[0], g_nk->width, g_nk->height);

  /* snapshots */
  g_nk->snap_read_idx  = -1; // no snapshot available yet
  g_nk->snap_write_idx = 0;

  g_nk->inited = true;
  return true;
}

static bool
nk_d3d12_cleanup(void)
{
  if (!g_nk) {
    return true;
  }

  /* Caller must ensure that no game-thread UI operations
   * or render callbacks are concurrently accessing g_nk. */

  /* A failed initialization may have submitted GPU work.
   * Do not release resources until that work has completed. */
  if (g_nk->inited || g_nk->gpu_work_pending) {
    if (!nk_d3d12_wait_idle()) {
      LOG_ERROR("D3D12 cleanup: GPU synchronization failed");
      return false;
    }

    g_nk->gpu_work_pending = false;
  }

  if (globals.ui_manager.ctx == &g_nk->nk_ctx) {
    ui_manager_shutdown(&globals.ui_manager);
  }

  g_nk->inited = false;

  if (g_nk->context_inited) {
    nk_free(&g_nk->nk_ctx);
    g_nk->context_inited = false;
  }

  /* Iterate over every slot, not just num_back_buffers.
   * Initialization may have failed partway through. */
  for (UINT i = 0; i < CONFIG_NK_D3D12_MAX_BACK_BUFFERS; ++i) {
    nk_d3d12_release_upload_buffer(&g_nk->vb_upload[i],   &g_nk->vb_mapped[i]);
    nk_d3d12_release_upload_buffer(&g_nk->ib_upload[i],   &g_nk->ib_mapped[i]);
    nk_d3d12_release_upload_buffer(&g_nk->cb_upload[i],   &g_nk->cb_mapped[i]);
    nk_d3d12_release_upload_buffer(&g_nk->font_upload[i], &g_nk->font_upload_mapped[i]);

    NK_RELEASE(ID3D12CommandAllocator, g_nk->frames[i].cmd_alloc);
    NK_RELEASE(ID3D12Resource,         g_nk->frames[i].back_buffer);
  }

  NK_RELEASE(ID3D12Resource,            g_nk->font_texture);
  NK_RELEASE(ID3D12GraphicsCommandList, g_nk->cmd_list);
  NK_RELEASE(ID3D12PipelineState,       g_nk->pso);
  NK_RELEASE(ID3D12RootSignature,       g_nk->root_sig);
  NK_RELEASE(ID3D12Fence,               g_nk->fence);

  NK_RELEASE(ID3D12DescriptorHeap, g_nk->srv_heap);
  NK_RELEASE(ID3D12DescriptorHeap, g_nk->rtv_heap);

  /* these references were acquired through GetDevice and QueryInterface during initialization */
  NK_RELEASE(IDXGISwapChain3, g_nk->swap_chain);
  NK_RELEASE(ID3D12Device, g_nk->device);

  if (g_nk->fence_event) {
    CloseHandle(g_nk->fence_event);
    g_nk->fence_event = NULL;
  }

  for (int i = 0; i < g_nk->mapped_font_count; ++i) {
    UnmapViewOfFile(g_nk->mapped_fonts[i]);
  }

  uint64_t committed = g_nk->arena.committed;

  /* Releases all CPU-side renderer allocations:
   * snapshots, fonts, glyph atlas, Nuklear state,
   * shaping context, temporary buffers, etc. */
  arena_destroy(&g_nk->arena);

  /* The descriptor itself belongs to globals.perm.
   * It remains valid after destroying the renderer arena. */
  mem_zero(g_nk, sizeof(*g_nk));

  /* renderer cannot be used again without preinitializing its CPU memory */
  g_nk->init_failed   = true;
  g_nk->snap_read_idx = -1;

  LOG_DEBUG("D3D12 cleanup: released %.2f MiB of committed CPU memory", (double)committed / (double)MB);
  return true;
}

void
nk_d3d12_shutdown(void)
{
  if (!nk_d3d12_cleanup()) {
    LOG_ERROR("D3D12 shutdown incomplete; resources retained");
  }
}

static bool
nk_d3d12_init(IDXGISwapChain *swap)
{
  if (g_nk->inited) {
    return true;
  }

  if (g_nk->init_failed || !g_nk->cmd_queue) {
    return false;
  }

  LOG_DEBUG("D3D12 renderer initialization started");

  if (nk_d3d12_init_impl(swap)) {
    LOG_DEBUG("D3D12 renderer initialized: %.2f MiB CPU memory", (double)g_nk->arena.committed / (double)MB);
    return true;
  }

  g_nk->init_failed = true;

  LOG_ERROR("D3D12 initialization failed; rolling back");

  if (nk_d3d12_cleanup()) {
    LOG_DEBUG("D3D12 initialization rolled back");
  } else {
    LOG_ERROR("D3D12 rollback incomplete; resources retained");
  }
  return false;
}

void
nk_d3d12_commit(struct nk_context *ctx)
{
  nk_d3d12_snapshot_t *snap = &g_nk->snap[g_nk->snap_write_idx];
  snap->vertex_count        = 0;
  snap->index_count         = 0;
  snap->command_count       = 0;
  snap->viewport_w          = g_nk->width;
  snap->viewport_h          = g_nk->height;

  /* configure nk_convert to output into our vertex layout */
  static const struct nk_draw_vertex_layout_element vertex_layout[] = {
    {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, offsetof(nk_d3d12_vertex_t, pos)},
    {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, offsetof(nk_d3d12_vertex_t, uv)},
    {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, offsetof(nk_d3d12_vertex_t, col)},
    {NK_VERTEX_LAYOUT_END},
  };

  if (!snap->vertices || !snap->indices || !snap->commands) {
    return;
  }
  PROF_SCOPE_BEGIN("nk_d3d12.commit", commit);

  struct nk_convert_config cfg = {
    .vertex_layout        = vertex_layout,
    .vertex_size          = sizeof(nk_d3d12_vertex_t),
    .vertex_alignment     = ALIGNOF(nk_d3d12_vertex_t),
    .shape_AA             = NK_ANTI_ALIASING_ON,
    .line_AA              = NK_ANTI_ALIASING_ON,
    .circle_segment_count = 22,
    .curve_segment_count  = 22,
    .arc_segment_count    = 22,
    .global_alpha         = 1.0f,
    .tex_null             = g_nk->null_tex,
  };

  /* temporary nk_buffers pointing into our snapshot arrays */
  struct nk_buffer vbuf;
  struct nk_buffer ibuf;
  nk_buffer_init_fixed(&vbuf, snap->vertices, CONFIG_NK_D3D12_MAX_VERTICES * sizeof(nk_d3d12_vertex_t));
  nk_buffer_init_fixed(&ibuf, snap->indices, CONFIG_NK_D3D12_MAX_INDICES * sizeof(nk_draw_index));

  /* reset the command buffer for re-use */
  nk_buffer_clear(&g_nk->nk_cmds);

  PROF_SCOPE_BEGIN("nk_convert", convert);
  nk_flags convert_result = nk_convert(ctx, &g_nk->nk_cmds, &vbuf, &ibuf, &cfg);
  PROF_SCOPE_END(convert);
  if (convert_result != NK_CONVERT_SUCCESS) {
    LOG_WARN("%llu: nk_convert failed: 0x%08X", globals.frame_counter, convert_result);
    nk_clear(ctx);
    PROF_SCOPE_END(commit);
    return;
  }

  nk_d3d12_sync_font_atlas();

  snap->vertex_count = (uint32_t)(vbuf.allocated / sizeof(nk_d3d12_vertex_t));
  snap->index_count  = (uint32_t)(ibuf.allocated / sizeof(nk_draw_index));

  /* walk the draw commands and flatten them into a snapshot */
  uint32_t cmd_idx    = 0;
  uint32_t idx_offset = 0;

  const struct nk_draw_command *cmd;
  nk_draw_foreach(cmd, ctx, &g_nk->nk_cmds)
  {
    if (!cmd->elem_count) {
      continue;
    }

    if (cmd_idx >= CONFIG_NK_D3D12_MAX_DRAW_CMDS) {
      break;
    }

    nk_d3d12_draw_cmd_t *dc = &snap->commands[cmd_idx++];
    dc->elem_count          = cmd->elem_count;
    dc->idx_offset          = idx_offset;
    dc->vtx_offset          = 0;
    dc->clip_x              = cmd->clip_rect.x;
    dc->clip_y              = cmd->clip_rect.y;
    dc->clip_w              = cmd->clip_rect.w;
    dc->clip_h              = cmd->clip_rect.h;
    dc->has_texture         = true;

    idx_offset += cmd->elem_count;
  }

  snap->command_count = cmd_idx;

  nk_clear(ctx);

  /* publish: atomically make this snapshot the one the render thread reads.
   * the render thread reads snap_read_idx; we swap our write slot in. */
  int prev_write = g_nk->snap_write_idx;
  InterlockedExchange(&g_nk->snap_read_idx, (LONG)prev_write);

  /* next frame we write to the OTHER slot */
  g_nk->snap_write_idx = 1 - prev_write;
  PROF_SCOPE_END(commit);
}

void
nk_d3d12_render(void)
{
  if (!g_nk->inited) {
    return;
  }

  /* read the latest snapshot index atomically */
  LONG read_idx = InterlockedCompareExchange(&g_nk->snap_read_idx, -1, -1);
  if (read_idx < 0 || read_idx > 1) {
    return; // no snapshot committed yet
  }

  nk_d3d12_snapshot_t *snap = &g_nk->snap[read_idx];
  if (snap->command_count == 0 || snap->vertex_count == 0) {
    return;
  }

  if (!snap->vertices || !snap->indices || !snap->commands) {
    return;
  }

  UINT back_idx = IDXGISwapChain3_GetCurrentBackBufferIndex(g_nk->swap_chain);
  if (back_idx >= g_nk->num_back_buffers) {
    return;
  }

  nk_d3d12_frame_t *frame = &g_nk->frames[back_idx];

  PROF_SCOPE_BEGIN("nk_d3d12.render", render);

  PROF_SCOPE_BEGIN("nk_d3d12.render_wait", render_wait);
  if (!nk_d3d12_wait_for_fence(frame->fence_value)) {
    PROF_SCOPE_END(render_wait);
    PROF_SCOPE_END(render);
    return;
  }
  PROF_SCOPE_END(render_wait);

  bool update_font = InterlockedExchange(&g_nk->font_texture_dirty, 0) != 0;
  if (update_font) {
    PROF_SCOPE_BEGIN("nk_d3d12.font_upload", font_upload);
    uint64_t src_pitch = (uint64_t)g_nk->font_atlas_width * 4;
    uint64_t dst_pitch = g_nk->font_footprint.Footprint.RowPitch;
    AcquireSRWLockShared(&g_nk_font_lock);
    for (UINT y = 0; y < g_nk->font_num_rows; ++y) {
      mem_copy((nk_byte *)g_nk->font_upload_mapped[back_idx] + g_nk->font_footprint.Offset + (uint64_t)y * dst_pitch,
               g_nk->font_pixels + (uint64_t)y * src_pitch,
               g_nk->font_row_bytes);
    }
    ReleaseSRWLockShared(&g_nk_font_lock);
    PROF_SCOPE_END(font_upload);
  }

  PROF_SCOPE_BEGIN("nk_d3d12.geometry_upload", geometry_upload);
  mem_copy(g_nk->vb_mapped[back_idx], snap->vertices, snap->vertex_count * sizeof(nk_d3d12_vertex_t));
  mem_copy(g_nk->ib_mapped[back_idx], snap->indices,  snap->index_count  * sizeof(nk_draw_index));
  PROF_SCOPE_END(geometry_upload);

  /* upload projection matrix (orthographic, top-left origin) */
  float L = 0.0f;
  float R = (float)snap->viewport_w;
  float T = 0.0f;
  float B = (float)snap->viewport_h;

  /* column-major 4x4 orthographic projection */
  float proj[16] = {
    2.0f / (R - L),
    0.0f,
    0.0f,
    0.0f,
    0.0f,
    2.0f / (T - B),
    0.0f,
    0.0f,
    0.0f,
    0.0f,
    0.5f,
    0.0f,
    (R + L) / (L - R),
    (T + B) / (B - T),
    0.5f,
    1.0f,
  };
  mem_copy(g_nk->cb_mapped[back_idx], proj, sizeof(proj));

  PROF_SCOPE_BEGIN("nk_d3d12.command_record", command_record);
  ID3D12CommandAllocator_Reset(frame->cmd_alloc);
  ID3D12GraphicsCommandList_Reset(g_nk->cmd_list, frame->cmd_alloc, g_nk->pso);

  if (update_font) {
    D3D12_RESOURCE_BARRIER to_copy = {
      .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
      .Transition = {
        .pResource   = g_nk->font_texture,
        .StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
        .StateAfter  = D3D12_RESOURCE_STATE_COPY_DEST,
        .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
      },
    };
    D3D12_RESOURCE_BARRIER to_draw = to_copy;
    to_draw.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    to_draw.Transition.StateAfter  = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

    D3D12_TEXTURE_COPY_LOCATION dst = {
      .pResource        = g_nk->font_texture,
      .Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
      .SubresourceIndex = 0,
    };
    D3D12_TEXTURE_COPY_LOCATION src = {
      .pResource       = g_nk->font_upload[back_idx],
      .Type            = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,
      .PlacedFootprint = g_nk->font_footprint,
    };

    ID3D12GraphicsCommandList_ResourceBarrier(g_nk->cmd_list, 1, &to_copy);
    ID3D12GraphicsCommandList_CopyTextureRegion(g_nk->cmd_list, &dst, 0, 0, 0, &src, NULL);
    ID3D12GraphicsCommandList_ResourceBarrier(g_nk->cmd_list, 1, &to_draw);
  }

  /* transition back buffer: PRESENT -> RENDER_TARGET */
  D3D12_RESOURCE_BARRIER barrier_rt = {
    .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
    .Transition =
      {
        .pResource   = frame->back_buffer,
        .StateBefore = D3D12_RESOURCE_STATE_PRESENT,
        .StateAfter  = D3D12_RESOURCE_STATE_RENDER_TARGET,
        .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
      },
  };
  ID3D12GraphicsCommandList_ResourceBarrier(g_nk->cmd_list, 1, &barrier_rt);

  /* set render target (we DON'T clear - we're drawing over the game) */
  ID3D12GraphicsCommandList_OMSetRenderTargets(g_nk->cmd_list, 1, &frame->rtv_handle, FALSE, NULL);

  /* set root signature + descriptor heap */
  ID3D12GraphicsCommandList_SetGraphicsRootSignature(g_nk->cmd_list, g_nk->root_sig);

  ID3D12DescriptorHeap *heaps[] = {
    g_nk->srv_heap,
  };
  ID3D12GraphicsCommandList_SetDescriptorHeaps(g_nk->cmd_list, 1, heaps);

  /* root param 0: CBV (projection matrix) */
  D3D12_GPU_VIRTUAL_ADDRESS cb_gpu_addr = ID3D12Resource_GetGPUVirtualAddress(g_nk->cb_upload[back_idx]);
  ID3D12GraphicsCommandList_SetGraphicsRootConstantBufferView(g_nk->cmd_list, 0, cb_gpu_addr);

  /* root param 1: SRV table (font atlas) */
  D3D12_GPU_DESCRIPTOR_HANDLE srv_gpu;
  g_nk->srv_heap->lpVtbl->GetGPUDescriptorHandleForHeapStart(g_nk->srv_heap, &srv_gpu);
  ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(g_nk->cmd_list, 1, srv_gpu);

  /* set viewport + scissor to full screen (individual draw cmds set scissor) */
  D3D12_VIEWPORT vp = {
    .Width    = (float)snap->viewport_w,
    .Height   = (float)snap->viewport_h,
    .MaxDepth = 1.0f,
  };
  ID3D12GraphicsCommandList_RSSetViewports(g_nk->cmd_list, 1, &vp);

  /* bind vertex + index buffers */
  D3D12_VERTEX_BUFFER_VIEW vbv = {
    .BufferLocation = ID3D12Resource_GetGPUVirtualAddress(g_nk->vb_upload[back_idx]),
    .SizeInBytes    = snap->vertex_count * sizeof(nk_d3d12_vertex_t),
    .StrideInBytes  = sizeof(nk_d3d12_vertex_t),
  };

  D3D12_INDEX_BUFFER_VIEW ibv = {
    .BufferLocation = ID3D12Resource_GetGPUVirtualAddress(g_nk->ib_upload[back_idx]),
    .SizeInBytes    = snap->index_count * sizeof(nk_draw_index),
    .Format         = DXGI_FORMAT_R32_UINT,
  };

  ID3D12GraphicsCommandList_IASetVertexBuffers(g_nk->cmd_list, 0, 1, &vbv);
  ID3D12GraphicsCommandList_IASetIndexBuffer(g_nk->cmd_list, &ibv);
  ID3D12GraphicsCommandList_IASetPrimitiveTopology(g_nk->cmd_list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

  /* issue draw commands */
  for (uint32_t i = 0; i < snap->command_count; ++i) {
    nk_d3d12_draw_cmd_t *dc = &snap->commands[i];

    /* scissor rect from nuklear's clip rect */
    LONG sx = (LONG)dc->clip_x;
    LONG sy = (LONG)dc->clip_y;
    LONG sw = (LONG)(dc->clip_x + dc->clip_w);
    LONG sh = (LONG)(dc->clip_y + dc->clip_h);

    /* clamp to viewport */
    sx = CLAMP_BOTTOM(sx, 0);
    sy = CLAMP_BOTTOM(sy, 0);
    sw = CLAMP_TOP(sw, (LONG)snap->viewport_w);
    sh = CLAMP_TOP(sh, (LONG)snap->viewport_h);

    if (sw <= sx || sh <= sy) {
      continue;
    }

    D3D12_RECT scissor = {sx, sy, sw, sh};
    ID3D12GraphicsCommandList_RSSetScissorRects(g_nk->cmd_list, 1, &scissor);
    ID3D12GraphicsCommandList_DrawIndexedInstanced(g_nk->cmd_list, dc->elem_count, 1, dc->idx_offset, dc->vtx_offset, 0);
  }

  /* transition back buffer: RENDER_TARGET -> PRESENT */
  D3D12_RESOURCE_BARRIER barrier_present = {
    .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
    .Transition =
      {
        .pResource   = frame->back_buffer,
        .StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET,
        .StateAfter  = D3D12_RESOURCE_STATE_PRESENT,
        .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
      },
  };
  ID3D12GraphicsCommandList_ResourceBarrier(g_nk->cmd_list, 1, &barrier_present);
  ID3D12GraphicsCommandList_Close(g_nk->cmd_list);
  PROF_SCOPE_END(command_record);

  PROF_SCOPE_BEGIN("nk_d3d12.execute", execute);
  {
    ID3D12CommandList *lists[] = {
      (ID3D12CommandList *)g_nk->cmd_list,
    };
    ID3D12CommandQueue_ExecuteCommandLists(g_nk->cmd_queue, 1, lists);
    g_nk->fence_counter += 1;
    frame->fence_value   = g_nk->fence_counter;
    ID3D12CommandQueue_Signal(g_nk->cmd_queue, g_nk->fence, g_nk->fence_counter);
  }
  PROF_SCOPE_END(execute);

  PROF_SCOPE_END(render);
}

void
nk_d3d12_resize_before(void)
{
  if (!g_nk->inited) {
    return;
  }

  /* must release all back buffer references before ResizeBuffers */
  if (!nk_d3d12_wait_idle()) {
    LOG_ERROR("Cannot release D3D12 back buffers safely");
    return;
  }

  nk_d3d12_release_rtvs();
}

void
nk_d3d12_resize_after(unsigned int w, unsigned int h)
{
  if (!g_nk->inited) {
    return;
  }

  g_nk->width  = w;
  g_nk->height = h;

  nk_d3d12_create_rtvs();
}

void
nk_d3d12_get_viewport_size(unsigned int *w, unsigned int *h)
{
  if (w) {
    *w = g_nk->width;
  }

  if (h) {
    *h = g_nk->height;
  }
}

void
nk_d3d12_set_command_queue(ID3D12CommandQueue *queue)
{
  if (queue && !g_nk->cmd_queue) {
    g_nk->cmd_queue = queue;
  }
}

bool
nk_d3d12_install_hooks(void)
{
  void *present_addr = NULL;
  void *resize_addr  = NULL;

  /* dummy window */
  WNDCLASSEXW wc = {
    .cbSize        = sizeof(wc),
    .lpfnWndProc   = DefWindowProcW,
    .lpszClassName = L"nk_dummy_wc",
    .hInstance     = GetModuleHandleW(NULL),
  };
  RegisterClassExW(&wc);

  HWND dummy_hwnd = CreateWindowExW(0, L"nk_dummy_wc", L"", WS_OVERLAPPED, 0, 0, 4, 4, NULL, NULL, wc.hInstance, NULL);

  /* D3D11 device + swap chain */
  DXGI_SWAP_CHAIN_DESC sc_desc = {
    .BufferDesc =
      {
        .Width  = 4,
        .Height = 4,
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
      },
    .SampleDesc.Count = 1,
    .BufferUsage      = DXGI_USAGE_RENDER_TARGET_OUTPUT,
    .BufferCount      = 1,
    .OutputWindow     = dummy_hwnd,
    .Windowed         = TRUE,
    .SwapEffect       = DXGI_SWAP_EFFECT_DISCARD,
  };

  D3D_FEATURE_LEVEL    feat_level = D3D_FEATURE_LEVEL_11_0;
  IDXGISwapChain      *dummy_swap = NULL;
  ID3D11Device        *dummy_dev  = NULL;
  ID3D11DeviceContext *dummy_ctx  = NULL;

  HRESULT hr = D3D11CreateDeviceAndSwapChain(NULL,
                                             D3D_DRIVER_TYPE_HARDWARE,
                                             NULL,
                                             0,
                                             &feat_level,
                                             1,
                                             D3D11_SDK_VERSION,
                                             &sc_desc,
                                             &dummy_swap,
                                             &dummy_dev,
                                             NULL,
                                             &dummy_ctx);

  if (FAILED(hr)) {
    LOG_ERROR("D3D11CreateDeviceAndSwapChain failed: 0x%08lX", hr);
    DestroyWindow(dummy_hwnd);
    UnregisterClassW(L"nk_dummy_wc", wc.hInstance);
    return false;
  }

  /* read vtable */
  void **sc_vtable = *(void ***)dummy_swap;
  present_addr     = sc_vtable[DXGI_SWAPCHAIN_PRESENT_VTIDX];
  resize_addr      = sc_vtable[DXGI_SWAPCHAIN_RESIZEBUFFERS_VTIDX];

  /* cleanup */
  ID3D11DeviceContext_Release(dummy_ctx);
  ID3D11Device_Release(dummy_dev);
  IDXGISwapChain_Release(dummy_swap);
  DestroyWindow(dummy_hwnd);
  UnregisterClassW(L"nk_dummy_wc", wc.hInstance);

  if (!present_addr) {
    LOG_ERROR("failed to obtain DXGI vtable addresses");
    return false;
  }

  MH_STATUS mh = MH_CreateHook(present_addr, (LPVOID)present_hook, (LPVOID *)&g_present_real);
  if (mh != MH_OK) {
    LOG_ERROR("failed to hook Present: %s", MH_StatusToString(mh));
    return false;
  }
  MH_EnableHook(present_addr);

  if (resize_addr) {
    mh = MH_CreateHook(resize_addr, (LPVOID)resize_buffers_hook, (LPVOID *)&g_resize_buffers_real);
    if (mh != MH_OK) {
      LOG_WARN("failed to hook ResizeBuffers: %s", MH_StatusToString(mh));
    } else {
      MH_EnableHook(resize_addr);
    }
  }

  return true;
}

HRESULT STDMETHODCALLTYPE
present_hook(IDXGISwapChain *self, UINT sync_interval, UINT flags)
{
  if (!g_nk->inited) {
    if (!g_nk->init_failed && g_nk->cmd_queue) {
      nk_d3d12_init(self);
    }
  } else {
    if (globals.ui_manager.inited) {
      nk_d3d12_render();
    }
  }

  return g_present_real(self, sync_interval, flags);
}

HRESULT STDMETHODCALLTYPE
resize_buffers_hook(IDXGISwapChain *self, UINT count, UINT w, UINT h, DXGI_FORMAT fmt, UINT flags)
{
  /* release back buffer references BEFORE the resize */
  nk_d3d12_resize_before();

  HRESULT hr = g_resize_buffers_real(self, count, w, h, fmt, flags);
  if (SUCCEEDED(hr)) {
    DXGI_SWAP_CHAIN_DESC desc;
    IDXGISwapChain_GetDesc(self, &desc);

    nk_d3d12_resize_after(desc.BufferDesc.Width, desc.BufferDesc.Height);
  }
  return hr;
}

