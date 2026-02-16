#include "ogpch.h"
#include "Material.h"

namespace OpenGraphics
{
    float Material::GetFloat(const std::string& name) const
    {
        return GetProperty<float>(name);
    }

    Vector4D Material::GetVector(const std::string& name) const
    {
        return GetProperty<Vector4D>(name);
    }

    Color Material::GetColor(const std::string& name) const
    {
        return GetProperty<Color>(name);
    }

    Ref<Texture> Material::GetTexture(const std::string& name) const
    {
        return GetProperty<Ref<Texture>>(name);
    }

    void Material::SetFloat(const std::string& name, const float& value)
    {
        SetProperty<MaterialPropertyType::Float>(name, value);
    }

    void Material::SetVector(const std::string& name, const Vector4D& vector)
    {
        SetProperty<MaterialPropertyType::Vector>(name, vector);
    }

    void Material::SetColor(const std::string& name, const Color& color)
    {
        SetProperty<MaterialPropertyType::Color>(name, color);
    }

    void Material::SetTexture(const std::string& name, const Ref<Texture>& texture)
    {
        SetProperty<MaterialPropertyType::Texture>(name, texture);
    }
}
