#version 460 core

#include "PBRFunctions.glsl"

struct GoogleFilamentSurfaceData {
    vec4 baseColor;
    float metallic;
    float roughness;
    float occlusion; // 1 = not occluded. It only affects the light of the environment
    float reflectance;
    vec3 emissiveColor;
    float emissiveIntensity;
};

vec3 AmbientGoogleFilament(GoogleFilamentSurfaceData surface) {
    // Ambient component
    return surface.baseColor.rgb * 0.01 * surface.occlusion;
}

vec3 LightGoogleFilamentWorld(Light light, GoogleFilamentSurfaceData surface, vec3 worldViewDirection, vec3 worldNormal) {
    vec3 color = vec3(0.0);

    // Surface parameters
    vec3 baseColor = surface.baseColor.rgb;
    float metallic = surface.metallic;
    float perceptualRoughness = max(0.04, surface.roughness); // Preserve specular highlights

    float roughness = perceptualRoughness * perceptualRoughness;
    vec3 F0 = GetBaseReflectivity(baseColor, metallic, surface.reflectance);

    // Lighting vectors
    vec3 L = normalize(light.direction);
    vec3 V = normalize(worldViewDirection);
    vec3 H = normalize(L + V);
    vec3 N = worldNormal;

    float NdotL = max(dot(N, L), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float HdotL = max(dot(H, L), 0.0);
    float HdotV = max(dot(H, V), 0.0);

    // PBR parameters
    float D = DistributionGGX(NdotH, roughness);
    float Vis = VisibilitySmithGGXCorrelated(NdotV, NdotL, roughness);
    vec3 F = FresnelSchlick(HdotV, F0);

    // Diffuse component
    float phiDiff = max(0.0, dot(normalize(V - N * NdotV), normalize(L - N * NdotL)));
    vec3 diffuse = (1.0 - metallic) * baseColor * DiffuseOrenNayar(NdotV, NdotL, phiDiff, roughness);

    // Specular component
    vec3 specular = D * Vis * F; // Vis already includes the 1 / (4 * NdotV * NdotL) factor of the Cook-Torrance BRDF

    // Incoming radiance
    vec3 radiance = light.color * light.intensity * light.attenuation * NdotL;

    color = diffuse + specular;
    color *= radiance;
    return color;
}

vec3 DirectionalLightGoogleFilamentWorld(DirectionalLight directionalLight, GoogleFilamentSurfaceData surface, vec3 worldPos, vec3 worldNormal) {
    vec3 worldViewDirection = normalize(u_CameraPosition - worldPos);

    Light light;
    light.color = directionalLight.color;
    light.intensity = directionalLight.intensity;
    light.direction = normalize(-directionalLight.direction);
    light.attenuation = 1.0;  // Directional light does not attenuate w.r.t. distance

    return LightGoogleFilamentWorld(light, surface, worldViewDirection, worldNormal);
}

vec3 PointLightGoogleFilamentWorld(PointLight pointLight, GoogleFilamentSurfaceData surface, vec3 worldPos, vec3 worldNormal) {
    vec3 lightDirection = normalize(pointLight.position - worldPos);
    vec3 worldViewDirection = normalize(u_CameraPosition - worldPos);

    float dist = distance(pointLight.position, worldPos);
    // Prevent division by zero assuming the light is a sphere of 1cm radius
    float distanceAttenuation = 1.0 / max(dist * dist, 0.0001);
    // Epic Games windowing falloff to get the lights to reach zero radiance at radius distance
    float smoothFactor = max(1.0 - pow(dist / pointLight.radius, 4.0), 0.0);
    distanceAttenuation *= smoothFactor * smoothFactor;

    Light light;
    light.color = pointLight.color;
    light.intensity = pointLight.intensity;
    light.direction = lightDirection;
    light.attenuation = distanceAttenuation;

    return LightGoogleFilamentWorld(light, surface, worldViewDirection, worldNormal);
}

vec3 SpotLightGoogleFilamentWorld(SpotLight spotLight, GoogleFilamentSurfaceData surface, vec3 worldPos, vec3 worldNormal) {
    vec3 lightDirection = normalize(spotLight.position - worldPos);
    vec3 worldViewDirection = normalize(u_CameraPosition - worldPos);

    float dist = distance(spotLight.position, worldPos);
    // Prevent division by zero assuming the light is a sphere of 1cm radius
    float distanceAttenuation = 1.0 / max(dist * dist, 0.0001);
    // Epic Games windowing falloff to get the lights to reach zero radiance at radius distance
    float smoothFactor = max(1.0 - pow(dist / spotLight.radius, 4.0), 0.0);
    distanceAttenuation *= smoothFactor * smoothFactor;

    float theta = dot(lightDirection, -spotLight.direction);
    // We invert the substraction because the cosine function (i.e. the dot product) goes
    // from 1 to 0 when increasing the angle from 0 to 90 degrees
    float epsilon = spotLight.innerCutoff - spotLight.outerCutoff;
    float spotIntensityAttenuation = clamp((theta - spotLight.outerCutoff) / epsilon, 0.0, 1.0);

    Light light;
    light.color = spotLight.color;
    light.intensity = spotLight.intensity;
    light.direction = lightDirection;
    light.attenuation = distanceAttenuation * spotIntensityAttenuation;

    return LightGoogleFilamentWorld(light, surface, worldViewDirection, worldNormal);
}

vec3 EnvironmentGoogleFilamentWorld(GoogleFilamentSurfaceData surface, vec3 worldPos, vec3 worldNormal)
{
    vec3 worldViewDirection = normalize(u_CameraPosition - worldPos);
    vec3 reflectionVector = normalize(reflect(-worldViewDirection, worldNormal));

    // Surface parameters
    vec3 baseColor = surface.baseColor.rgb;
    float metallic = surface.metallic;
    float perceptualRoughness = max(0.04, surface.roughness); // Preserve specular highlights

    float roughness = perceptualRoughness * perceptualRoughness;
    vec3 F0 = GetBaseReflectivity(baseColor, metallic, surface.reflectance);

    // Lighting vectors
    vec3 V = normalize(worldViewDirection);
    vec3 N = worldNormal;
    float NdotV = max(dot(N, V), 0.0);

    vec3 Ks = RadianceIBLIntegration(NdotV, roughness, F0);
    vec3 Kd = (1.0 - Ks) * (1.0 - metallic);

    vec3 diffuse = Kd * baseColor * EnvironmentDiffuseIBLWorld(worldNormal);
    vec3 specular = Ks * EnvironmentSpecularIBLWorld(perceptualRoughness, reflectionVector);

    return diffuse * surface.occlusion + specular * GetSpecularOcclusion(NdotV, surface.occlusion, roughness);
}

vec3 EmissiveGoogleFilamentWorld(GoogleFilamentSurfaceData surface, vec3 worldPos) {
    // Light that the surface gives off by itself, so it doesn't depend on the lights, the view or the occlusion
    return surface.emissiveColor * surface.emissiveIntensity;
}
