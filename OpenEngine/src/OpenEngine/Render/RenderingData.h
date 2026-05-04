#pragma once

#include "OpenEngine/Core/Base.h"
#include "OpenEngine/Render/Texture.h"
#include "OpenEngine/Render/Buffer.h"
#include "OpenEngine/Render/VertexArray.h"
#include "OpenEngine/Render/Pipeline.h"

namespace OpenGraphics
{
    enum class UBOBindingIndex
    {
        LightsData,
        CameraData,
        TransformData,
        COUNT
    };

    enum class TextureBindingIndex
    {
        Skybox = MAX_MATERIAL_TEXTURES,
        PreintegratedFG,
        COUNT
    };

    enum class ShadingModel
    {
        BlinnPhong,
        DisneyEpic,
        DisneyBeckmann,
        GoogleFilament,
        COUNT
    };

    class OPEN_API RenderingData
    {
    public:
        static void Init();
        static void Shutdown();

        // Skybox data
        static const Buffer& GetSkyboxVertexBuffer();
        static const Buffer& GetSkyboxIndexBuffer();
        static const VertexArray& GetSkyboxVertexArray();
        static const Ref<Texture>& GetSkyboxCubemapTexture();

        // Uniform buffers
        static Buffer& GetUniformBuffer(UBOBindingIndex index);

        // Common textures
        static const Ref<Texture>& GetBlackTexture();
        static const Ref<Texture>& GetWhiteTexture();
        static const Ref<Texture>& GetPreintegratedFGTexture();

        // NOTE: Some of these pipelines are dependent on the assigned gameobject
        // Pipelines
        static const Pipeline& GetPipeline(const ShadingModel& shadingModel);
        static const Pipeline& GetGameObjectsPipeline();  // For the materials which don't choose their own pipeline
        static const Pipeline& GetSkyboxPipeline();
        static const Pipeline& GetGizmosPipeline();

        // HACK: Should be managed by a somewhat Shader-Manager
        static const Ref<Shader>& GetPointGizmoShader();
    };
}