#pragma once

#include "OpenEngine/Math/Vector2D.h"
#include "OpenEngine/Math/Vector3D.h"
#include "OpenEngine/Math/Matrix4x4.h"
#include "OpenEngine/Math/Color.h"

#include "SkyboxVertices.h"

namespace OpenGraphics
{
    struct Vertex
    {
        Vector3D Position;
        Vector3D Normal = Vector3D(0, 0, 1);
        Vector3D Tangent = Vector3D(1, 0, 0);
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
        Vector3D Position; float _futureUse = 0.0f;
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

    inline static constexpr int MAX_DIRECTIONAL_LIGHTS = 8;
    inline static constexpr int MAX_POINT_LIGHTS = 64;
    inline static constexpr int MAX_SPOT_LIGHTS = 32;

    inline static constexpr auto DIRECTIONAL_LIGHTS_OFFSET = sizeof(int32_t) * 4;
    inline static constexpr auto POINT_LIGHTS_OFFSET = DIRECTIONAL_LIGHTS_OFFSET + sizeof(DirectionalLight) * MAX_DIRECTIONAL_LIGHTS;
    inline static constexpr auto SPOT_LIGHTS_OFFSET = POINT_LIGHTS_OFFSET + sizeof(PointLight) * MAX_POINT_LIGHTS;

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
        Vector3D Position;
        float _futureUse = 0.0f;
    };

    inline VertexAttribBinding GetRenderEntityVertexBinding()
    {
        return VertexAttribBinding{
            {ShaderDataType::Float3, "a_Position"},
            {ShaderDataType::Float3, "a_Normal"},
            {ShaderDataType::Float3, "a_Tangent"},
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
