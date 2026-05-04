#version 460 core

#ifndef _ENVIRONMENT_
#define _ENVIRONMENT_

#include "EngineTextures.glsl"
#include "IBLFunctions.glsl"

vec3 EnvironmentDiffuseReflectionSimple(vec3 worldNormal, vec3 worldDirection, float perceptualRoughness)
{
    vec3 diffColor = textureLod(u_Skybox, worldDirection, 10).rgb;
    float diff = max(dot(worldNormal, worldDirection), 0.0);
    return diffColor * diff;
}

vec3 EnvironmentSpecularReflectionSimple(vec3 worldDirection, float perceptualRoughness)
{
    float roughness = perceptualRoughness * perceptualRoughness;
    float mipLevel = roughness * 10.0;
    vec3 specColor = textureLod(u_Skybox, worldDirection, mipLevel).rgb;
    return specColor;
}

vec3 EnvironmentDiffuseIBLWorld(vec3 worldNormal)
{
    const float GAMMA = 2.2;

    vec3 diffuseDominantDirection = worldNormal;
    float diffuseLowMip = 9.6;
    vec3 diffuseImageLighting = textureLod(u_Skybox, diffuseDominantDirection, diffuseLowMip).rgb;
    diffuseImageLighting = pow(diffuseImageLighting, vec3(GAMMA));
    return diffuseImageLighting;
}

vec3 EnvironmentSpecularIBLWorld(float perceptualRoughness, vec3 worldDirection)
{
    const float GAMMA = 2.2;

    float roughness = perceptualRoughness * perceptualRoughness;
    float mipLevel = roughness * 10.0;
    vec3 specularImageLighting = textureLod(u_Skybox, worldDirection, mipLevel).rgb;
    specularImageLighting = pow(specularImageLighting, vec3(GAMMA));
    return specularImageLighting;
}

#endif
