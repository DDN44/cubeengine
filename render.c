#include <SDL3/SDL.h>
#include <stdio.h>

SDL_GPUDevice* gpu;

SDL_GPUGraphicsPipeline* pipeline;
SDL_GPUBuffer* vertbuffer;

struct vert
{
    float x, y, z;
    float r, g, b, a;
};

struct vert verts[] = 
{
    {0.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},     
    {-0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},   
    {0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f}     
};

SDL_GPUShader* vertshader;
SDL_GPUShader* fragshader;

SDL_GPUShaderCreateInfo vertshaderinfo = {0};
SDL_GPUShaderCreateInfo fragshaderinfo = {0};

SDL_GPUGraphicsPipelineCreateInfo pipelineinfo = {0};

SDL_GPUVertexBufferDescription vertbufferinfo[1];

SDL_GPUVertexAttribute vertattributes[2];

SDL_GPUColorTargetDescription colordesc[1];

SDL_GPUColorTargetInfo rendercolorinfo = {0};

SDL_GPUTexture* swaptexture;

SDL_GPUBufferCreateInfo bufferinfo = {0};

SDL_GPUTransferBufferCreateInfo transferbufferinfo = {0};

SDL_GPUTransferBuffer* transferbuffer;

void init_render(SDL_Window* w)
{
    gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan");
    SDL_ClaimWindowForGPUDevice(gpu, w);
    
    size_t sizevertcode;
    void* vertcode = SDL_LoadFile("rawvert.vert.spv", &sizevertcode);

    size_t sizefragcode;
    void* fragcode = SDL_LoadFile("rawcolor.frag.spv", &sizefragcode);

    vertshaderinfo.code = vertcode;
    vertshaderinfo.code_size = sizevertcode;
    vertshaderinfo.entrypoint = "main";
    vertshaderinfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
    vertshaderinfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    vertshaderinfo.num_samplers = 0;
    vertshaderinfo.num_storage_buffers = 0;
    vertshaderinfo.num_storage_textures = 0;
    vertshaderinfo.num_uniform_buffers = 0;

    vertshader = SDL_CreateGPUShader(gpu, &vertshaderinfo);
    if(vertshader == NULL)
    {
        printf("Vert Shader Error");
        return;
    }

    fragshaderinfo.code = fragcode;
    fragshaderinfo.code_size = sizefragcode;
    fragshaderinfo.entrypoint = "main";
    fragshaderinfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
    fragshaderinfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    fragshaderinfo.num_samplers = 0;
    fragshaderinfo.num_storage_buffers = 0;
    fragshaderinfo.num_storage_textures = 0;
    fragshaderinfo.num_uniform_buffers = 0;

    fragshader = SDL_CreateGPUShader(gpu, &fragshaderinfo);
    if(fragshader == NULL)
    {
        printf("Frag Shader Error");
        return;
    }

    SDL_free(vertcode);
    SDL_free(fragcode);

    pipelineinfo.vertex_shader = vertshader;
    pipelineinfo.fragment_shader = fragshader;
    pipelineinfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

    vertbufferinfo[0].slot = 0;
    vertbufferinfo[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    vertbufferinfo[0].instance_step_rate = 0;
    vertbufferinfo[0].pitch = sizeof(struct vert);

    pipelineinfo.vertex_input_state.num_vertex_buffers = 1;
    pipelineinfo.vertex_input_state.vertex_buffer_descriptions = vertbufferinfo;

    vertattributes[0].buffer_slot = 0;
    vertattributes[0].location = 0;
    vertattributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
    vertattributes[0].offset = 0;

    vertattributes[1].buffer_slot = 0;
    vertattributes[1].location = 1;
    vertattributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
    vertattributes[1].offset = sizeof(float) * 3;

    pipelineinfo.vertex_input_state.num_vertex_attributes = 2;
    pipelineinfo.vertex_input_state.vertex_attributes = vertattributes;

    colordesc[0].format = SDL_GetGPUSwapchainTextureFormat(gpu, w);
    
    pipelineinfo.target_info.num_color_targets = 1;
    pipelineinfo.target_info.color_target_descriptions = colordesc;

    pipeline = SDL_CreateGPUGraphicsPipeline(gpu, &pipelineinfo);

    SDL_ReleaseGPUShader(gpu, vertshader);
    SDL_ReleaseGPUShader(gpu, fragshader);

    bufferinfo.size = sizeof(verts);
    bufferinfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    vertbuffer = SDL_CreateGPUBuffer(gpu, &bufferinfo);

    transferbufferinfo.size = sizeof(verts);
    transferbufferinfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transferbuffer = SDL_CreateGPUTransferBuffer(gpu, &transferbufferinfo);

    struct vert* data = (struct vert*)SDL_MapGPUTransferBuffer(gpu, transferbuffer, false);

    SDL_memcpy(data, verts, sizeof(verts));

    SDL_UnmapGPUTransferBuffer(gpu, transferbuffer);

    SDL_GPUCommandBuffer* cmdbuffer = SDL_AcquireGPUCommandBuffer(gpu);
    SDL_GPUCopyPass* copypass = SDL_BeginGPUCopyPass(cmdbuffer);

    SDL_GPUTransferBufferLocation location;
    location.transfer_buffer = transferbuffer;
    location.offset = 0;

    SDL_GPUBufferRegion bufferregion;
    bufferregion.buffer = vertbuffer;
    bufferregion.size = sizeof(verts);
    bufferregion.offset = 0;

    SDL_UploadToGPUBuffer(copypass, &location, &bufferregion, true);

    SDL_EndGPUCopyPass(copypass);
    SDL_SubmitGPUCommandBuffer(cmdbuffer);
}

void render_draw(SDL_Window* w)
{
    SDL_GPUCommandBuffer* cmdbuffer = SDL_AcquireGPUCommandBuffer(gpu);

    uint32_t width, height;
    SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuffer, w, &swaptexture, &width, &height);

    rendercolorinfo.clear_color = (SDL_FColor){0.0f, 0.0f, 255.0f, 255.0f};
    rendercolorinfo.load_op = SDL_GPU_LOADOP_CLEAR;
    rendercolorinfo.store_op = SDL_GPU_STOREOP_STORE;
    rendercolorinfo.texture = swaptexture;

    SDL_GPURenderPass* renderpass = SDL_BeginGPURenderPass(cmdbuffer, &rendercolorinfo, 1, NULL);
    SDL_BindGPUGraphicsPipeline(renderpass, pipeline);

    SDL_GPUBufferBinding bufferbind[1];
    bufferbind[0].buffer = vertbuffer;
    bufferbind[0].offset = 0;

    SDL_BindGPUVertexBuffers(renderpass, 0, bufferbind, 1);

    SDL_DrawGPUPrimitives(renderpass, 3, 1, 0, 0);

    SDL_EndGPURenderPass(renderpass);
    SDL_SubmitGPUCommandBuffer(cmdbuffer);
}