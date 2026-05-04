#version 450 core

layout(location = 0) in vec3 v_TexCoords;

layout(location = 0) out vec4 o_Color;

#include "EngineTextures.glsl"

void main()
{
    o_Color = texture(u_Skybox, v_TexCoords);
}