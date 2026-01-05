#include "ogpch.h"
#include "LightComponent.h"

#include "GameObject.h"
#include "RenderComponent.h"
#include "OpenEngine/Math/Mathf.h"
#include "OpenEngine/Render/RenderingData.h"
#include "OpenEngine/Render/RenderStructs.h"

namespace OpenGraphics
{
    namespace Utils
    {
        static void AdjustLightData(LightData& lightData)
        {
            switch (lightData.Type)
            {
                // The target unit for directional lights is Lux
                case LightType::Directional:
                    lightData.Unit = PhotometricUnit::Lux;
                    break;
                // The target unit for point & spot lights is Candela
                case LightType::Point:
                    if (lightData.Unit == PhotometricUnit::Lumen)
                        lightData.Intensity *= Mathf::OneOverFourPi;
                    lightData.Unit = PhotometricUnit::Candela;
                    break;
                case LightType::Spot:
                    if (lightData.Unit == PhotometricUnit::Lumen)
                        lightData.Intensity *= Mathf::OneOverPi;  // Technically not physically correct, but it allows
                                                                  // decoupling of the cone from the luminous power
                    lightData.Unit = PhotometricUnit::Candela;
                    break;
                default:
                    break;
            }
        }
    }

    LightComponent::LightComponent(const Color& lightColor, const float intensity, const PhotometricUnit unit, const LightType type)
        : m_LightData(LightData{.LightColor = lightColor, .Intensity = intensity, .Unit = unit, .Type = type})
    {
    }

    LightComponent::LightComponent(const LightData& lightData)
        : m_LightData(lightData)
    {
    }

    Vector3D LightComponent::GetPosition() const
    {
        const Vector4D position = GetGameObject().GetTransform()->GetModelMatrix()[3];
        return Vector3D(position.x, position.y, position.z);
    }

    Vector3D LightComponent::GetDirection() const
    {
        const Vector4D zAxis4D = GetGameObject().GetTransform()->GetModelMatrix()[2];
        const Vector3D zAxis = Vector3D(zAxis4D.x, zAxis4D.y, zAxis4D.z);
        return -zAxis.Normalized();
    }

    void LightComponent::OnCreate()
    {
        // Advise the light manager to register a new light
    }

    void LightComponent::OnUpdate()
    {
        Utils::AdjustLightData(m_LightData);
    }

    void LightComponent::OnDestroy()
    {
        // Advise the light manager to unregister a new light
    }
}
