#version 460 core

#include "Camera.glsl"

#ifdef LOOSE_TRANSFORM
uniform mat4 u_Model;
uniform mat4 u_ModelView;
uniform mat4 u_ModelViewProj;
uniform mat4 u_Normal;
uniform mat4 u_NormalView;
uniform mat4 u_NormalViewProj;
#else
layout (std140, binding = UBO_TRANSFORM_DATA) uniform TransformData {
    uniform mat4 u_Model;
    uniform mat4 u_ModelView;
    uniform mat4 u_ModelViewProj;
    uniform mat4 u_Normal;
    uniform mat4 u_NormalView;
    uniform mat4 u_NormalViewProj;
};
#endif

uniform mat4 u_InverseModel;
uniform mat4 u_InverseModelView;
uniform mat4 u_InverseModelViewProj;
uniform mat4 u_InverseView;
uniform mat4 u_InverseViewProj;

// -1 if the model matrix mirrors the object (an odd number of negative scales, or a left-handed scene), otherwise 1
float GetModelMirrorSign() {
    return determinant(mat3(u_Model)) < 0.0 ? -1.0 : 1.0;
}

struct VertexPositionInputs {
    vec3 positionWorldSpace;
    vec3 positionViewSpace;
    vec4 positionClipSpace;
    vec4 positionNDC;
};

VertexPositionInputs GetVertexPositionInputs(vec3 positionObjectSpace) {
    VertexPositionInputs posInputs;
    posInputs.positionWorldSpace = (u_Model * vec4(positionObjectSpace, 1.0)).xyz;
    posInputs.positionViewSpace = (u_ModelView * vec4(positionObjectSpace, 1.0)).xyz;
    posInputs.positionClipSpace = u_ModelViewProj * vec4(positionObjectSpace, 1.0);

    vec4 ndc = posInputs.positionClipSpace * 0.5;

    // NOTE: for other graphics APIs. If their textures start at the top, projectionDirectionY must be -1, and z / w may
    // go from 0 to 1 instead of -1 to 1. Both depend on the API, not on the camera
    float projectionDirectionY = u_ProjectionParams.x;
    posInputs.positionNDC.xy = vec2(ndc.x, ndc.y * projectionDirectionY) + ndc.w;
    posInputs.positionNDC.zw = posInputs.positionClipSpace.zw;

    return posInputs;
}

struct VertexNormalInputs {
    vec3 normalWorldSpace;
    vec3 tangentWorldSpace;
    vec3 bitangentWorldSpace;
};

VertexNormalInputs GetVertexNormalInputs(vec3 normalObjectSpace) {
    VertexNormalInputs tbn;
    tbn.tangentWorldSpace = vec3(1.0, 0.0, 0.0);
    tbn.bitangentWorldSpace = vec3(0.0, 1.0, 0.0);
    tbn.normalWorldSpace = (u_Normal * vec4(normalObjectSpace, 1.0)).xyz;
    return tbn;
}

VertexNormalInputs GetVertexNormalInputs(vec3 normalObjectSpace, vec4 tangentObjectSpace) {
    VertexNormalInputs tbn;
    float sign = tangentObjectSpace.w * GetModelMirrorSign();
    tbn.normalWorldSpace = normalize((u_Normal * vec4(normalObjectSpace, 0.0)).xyz);
    tbn.tangentWorldSpace = normalize((u_Model * vec4(tangentObjectSpace.xyz, 0.0)).xyz);
    tbn.bitangentWorldSpace = cross(tbn.normalWorldSpace, tbn.tangentWorldSpace) * sign;
    return tbn;
}

vec3 GetSurfaceNormalWorldSpace(vec3 normalWorldSpace, vec3 normalTangentSpace, mat3 tbnMatrix, bool usingNormalmap) {
    vec3 surfNormal = normalize(normalWorldSpace);
    if (usingNormalmap) {
        normalTangentSpace = normalTangentSpace * 2.0 - 1.0;
        surfNormal = normalize(tbnMatrix * normalTangentSpace);
    }
    return surfNormal;
}
