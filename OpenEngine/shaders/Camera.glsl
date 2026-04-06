#version 460 core

#include "Defines.glsl"

layout (std140, binding = UBO_CAMERA_DATA) uniform CameraData {
    uniform mat4 u_View;
    uniform mat4 u_Projection;
    uniform mat4 u_ViewProj;
    uniform vec4 u_ProjectionParams;
    uniform vec3 u_CameraPosition;
    float _cameraFutureUse;
};
