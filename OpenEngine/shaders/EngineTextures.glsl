#version 460 core

#ifndef _ENGINE_TEXTURES_
#define _ENGINE_TEXTURES_

#include "Defines.glsl"

// Textures that the engine binds for every shader. They are declared only here, so no shader has to choose their units
layout(binding = TEXTURE_SKYBOX) uniform samplerCube u_Skybox;

// Part of a white environment which a surface reflects. x: perceptual roughness, y: NdotV.
layout(binding = TEXTURE_PREINTEGRATED_FG) uniform sampler2D u_PreintegratedFG;

#endif