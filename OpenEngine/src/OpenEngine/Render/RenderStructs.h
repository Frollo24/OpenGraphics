#pragma once

#include "OpenEngine/Math/Vector2D.h"
#include "OpenEngine/Math/Vector3D.h"
#include "OpenEngine/Math/Vector4D.h"
#include "OpenEngine/Math/Matrix4x4.h"
#include "OpenEngine/Math/Color.h"

#include "Common.h"
#include "SkyboxVertices.h"

namespace OpenGraphics
{
    struct Vertex
    {
        Vector3D Position;
        Vector3D Normal = Vector3D(0, 0, 1);
        Vector4D Tangent = Vector4D(1, 0, 0, 1); // w is -1 if the texture is mirrored, otherwise 1
        Vector3D Bitangent = Vector3D(0, 1, 0);
        Vector2D TexCoord = Vector2D(0, 0);
    };

    using Index = uint32_t;

    struct DirectionalLight
    {
        Vector3D Color;     float Intensity = 0.0f;
        Vector3D Direction; float _futureUse = 0.0f;
    };
    static_assert(sizeof(DirectionalLight) == 32);

    struct PointLight
    {
        Vector3D Color;    float Intensity = 0.0f;
        Vector3D Position; float Radius = 0.0f;
    };
    static_assert(sizeof(PointLight) == 32);

    struct SpotLight
    {
        Vector3D Color;     float Intensity = 0.0f;
        Vector3D Position;  float Radius = 0.0f;
        Vector3D Direction; float _futureUse = 0.0f;
        float InnerCutoff = 0.0f;
        float OuterCutoff = 0.0f;
        float _padding[2] = {};
    };
    static_assert(sizeof(SpotLight) == 64);

    struct LightsData
    {
        int32_t DirectionalLightCount = 0;
        int32_t PointLightCount = 0;
        int32_t SpotLightCount = 0;
        int32_t _futureUse = 0;
        std::array<DirectionalLight, MAX_DIRECTIONAL_LIGHTS> DirectionalLights{};
        std::array<PointLight, MAX_POINT_LIGHTS> PointLights{};
        std::array<SpotLight, MAX_SPOT_LIGHTS> SpotLights{};
    };

    struct CameraData
    {
        Matrix4x4 View = Matrix4x4::identity;
        Matrix4x4 Projection = Matrix4x4::identity;
        Matrix4x4 ViewProjection = Matrix4x4::identity;

        // x = 1 or -1 (-1 if projection is flipped)
        // y = near plane
        // z = far plane
        // w = 1/far plane
        Vector4D ProjectionParameters = Vector4D::zero;
        Vector3D Position;
        float _futureUse = 0.0f;
    };

    struct TransformData
    {
        Matrix4x4 Model = Matrix4x4::identity;
        Matrix4x4 ModelView = Matrix4x4::identity;
        Matrix4x4 ModelViewProj = Matrix4x4::identity;
        Matrix4x4 Normal = Matrix4x4::identity;
        Matrix4x4 NormalView = Matrix4x4::identity;
        Matrix4x4 NormalViewProj = Matrix4x4::identity;
    };
    static_assert(sizeof(TransformData) == 384);

    inline VertexAttribBinding GetRenderEntityVertexBinding()
    {
        return VertexAttribBinding{
            {ShaderDataType::Float3, "a_Position"},
            {ShaderDataType::Float3, "a_Normal"},
            {ShaderDataType::Float4, "a_Tangent"},
            {ShaderDataType::Float3, "a_Bitangent"},
            {ShaderDataType::Float2, "a_TexCoord"},
        };
    }

    inline VertexAttribBinding GetGizmoVertexBinding()
    {
        return VertexAttribBinding{
            {ShaderDataType::Float3, "a_Position"},
            {ShaderDataType::Float4, "a_Color"},
        };
    }

    inline VertexAttribBinding GetSkyboxVertexBinding() {
        return VertexAttribBinding{
            {ShaderDataType::Float3, "a_Position"},
        };
    }
}
