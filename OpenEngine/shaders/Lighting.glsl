#version 460 core

#include "Defines.glsl"

struct DirectionalLight {
    vec3 color;
    float intensity;
    vec3 direction;
};

struct PointLight {
    vec3 color;
    float intensity;
    vec3 position;
    float radius;
};

struct SpotLight {
    vec3 color;
    float intensity;
    vec3 position;
    float radius;
    vec3 direction;
    float _futureUse;
    float innerCutoff;
    float outerCutoff;
};

struct Light {
    vec3 color;
    float intensity;
    vec3 direction;
    float attenuation;
};

layout (std140, binding = UBO_LIGHTS_DATA) uniform Lights {
    uniform int u_DirectionalLightCount;
    uniform int u_PointLightCount;
    uniform int u_SpotLightCount;
    int _lightsFutureUse;
    uniform DirectionalLight u_DirectionalLights[MAX_DIRECTIONAL_LIGHTS];
    uniform PointLight u_PointLights[MAX_POINT_LIGHTS];
    uniform SpotLight u_SpotLights[MAX_SPOT_LIGHTS];
};

#include "BlinnPhongFunctions.glsl"
#include "DisneyEpicGamesFunctions.glsl"
#include "GoogleFilamentFunctions.glsl"
#include "DisneyBeckmannFunctions.glsl"
