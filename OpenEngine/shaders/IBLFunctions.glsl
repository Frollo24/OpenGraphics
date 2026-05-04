#version 460 core

#ifndef _IBL_FUNCTIONS_
#define _IBL_FUNCTIONS_

#include "Defines.glsl"
#include "EngineTextures.glsl"

// ============================================================
// IMAGE BASED LIGHTING FUNCTIONS
// ============================================================

// Radiance IBL Integration
vec3 RadianceIBLIntegration(float NdotV, float roughness, vec3 specular)
{
    vec2 preintegratedFG = texture(u_PreintegratedFG, vec2(roughness, NdotV)).rg;
    return specular * preintegratedFG.r + preintegratedFG.g;
}

// Part of the reflections which isn't occluded, from the occlusion of the whole hemisphere
float GetSpecularOcclusion(float NdotV, float occlusion, float roughness) {
    // Lagarde and de Rousiers 2014, "Moving Frostbite to Physically Based Rendering"
    return clamp(pow(NdotV + occlusion, exp2(-16.0 * roughness - 1.0)) - 1.0 + occlusion, 0.0, 1.0);
}

#endif
