#version 460 core
layout(location = 0) in vec3 v_WorldPosition;
layout(location = 1) in vec3 v_WorldNormal;
layout(location = 2) in vec2 v_TexCoord;
layout(location = 3) in mat3 v_TBN;

layout(location = 0) out vec4 o_Color;

layout(binding = 0) uniform sampler2D u_BaseColorTexture;
layout(binding = 1) uniform sampler2D u_NormalTexture;
layout(binding = 2) uniform sampler2D u_MetallicTexture;
layout(binding = 3) uniform sampler2D u_RoughnessTexture;
layout(binding = 4) uniform sampler2D u_OcclusionTexture;
layout(binding = 5) uniform sampler2D u_EmissiveTexture;

uniform vec4 u_MainColor;

struct Material {
    vec4 baseColor;
    float metallic;
    float roughness;
    float occlusionStrength;
    float reflectance;
    vec4 emissiveColor;
};

uniform Material u_Material;

#include "Transform.glsl"
#include "Lighting.glsl"

void main() {
    int textureSz = textureSize(u_NormalTexture, 0).x;
    bool usingNormalmap = textureSz > 1 ? true : false;
    vec3 normalTS = usingNormalmap ? texture(u_NormalTexture, v_TexCoord).xyz : vec3(0.0, 0.0, 1.0);
    vec3 normalWS = GetSurfaceNormalWorldSpace(v_WorldNormal, normalTS, v_TBN, usingNormalmap);

    DisneyBeckmannSurfaceData beckmannData;
    beckmannData.baseColor = texture(u_BaseColorTexture, v_TexCoord) * u_Material.baseColor;
    beckmannData.metallic = texture(u_MetallicTexture, v_TexCoord).b * u_Material.metallic;
    beckmannData.roughness = texture(u_RoughnessTexture, v_TexCoord).g * u_Material.roughness;
    beckmannData.occlusion = mix(1.0, texture(u_OcclusionTexture, v_TexCoord).r, u_Material.occlusionStrength);
    beckmannData.reflectance = u_Material.reflectance;
    beckmannData.emissiveColor = texture(u_EmissiveTexture, v_TexCoord).rgb * u_Material.emissiveColor.rgb;
    beckmannData.emissiveIntensity = u_Material.emissiveColor.w;

    vec3 finalColor = vec3(0.0);
    finalColor += AmbientDisneyBeckmann(beckmannData);
    for (int i = 0; i < u_DirectionalLightCount; i++)
        finalColor += DirectionalLightDisneyBeckmannWorld(u_DirectionalLights[i], beckmannData, v_WorldPosition, normalWS);
    for (int i = 0; i < u_PointLightCount; i++)
        finalColor += PointLightDisneyBeckmannWorld(u_PointLights[i], beckmannData, v_WorldPosition, normalWS);
    for (int i = 0; i < u_SpotLightCount; i++)
        finalColor += SpotLightDisneyBeckmannWorld(u_SpotLights[i], beckmannData, v_WorldPosition, normalWS);
    finalColor += EnvironmentDisneyBeckmannWorld(beckmannData, v_WorldPosition, normalWS);
    finalColor += EmissiveDisneyBeckmannWorld(beckmannData, v_WorldPosition);

    // TODO: make the HDR to 0..1 range conversion into separate functions
    finalColor = finalColor / (finalColor + vec3(1.0));
    o_Color = vec4(finalColor, 1.0);
}
