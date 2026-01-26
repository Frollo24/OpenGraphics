#pragma once

namespace OpenGraphics
{
    template<typename T>
    T Material::GetProperty(const std::string& name) const
    {
        const auto propertyLocation = Properties.find(name);
        if (propertyLocation == Properties.end())
            return T{};

        const T* value = std::get_if<T>(&propertyLocation->second.Value);
        return value ? *value : T{};
    }

    template<MaterialPropertyType propType, typename T>
    void Material::SetProperty(const std::string& name, const T& value)
    {
        const auto [propertyLocation, isNew] = Properties.try_emplace(name, MaterialProperty{
            .Key = name,
            .Type = propType,
            .Value = value
        });
        if (isNew)
            return;

        MaterialProperty& materialProperty = propertyLocation->second;
        if (!std::holds_alternative<T>(materialProperty.Value))
        {
            Logger::Warn("{} property of material {} is of type {}",
                name, Name, MaterialPropertyTypeToString(materialProperty.Type));
            return;
        }

        materialProperty.Value = value;
    }
}
