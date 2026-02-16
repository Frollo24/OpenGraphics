#pragma once

#include "OpenEngine/Core/Base.h"

#include "OpenEngine/Math/Vector4D.h"
#include "OpenEngine/Math/Color.h"
#include "OpenEngine/Render/Pipeline.h"
#include "OpenEngine/Render/Texture.h"

namespace OpenGraphics
{
    enum class MaterialPropertyType
    {
        Unknown = 0,
        Float,
        Vector,
        Color,
        Texture
    };

    static std::string_view MaterialPropertyTypeToString(const MaterialPropertyType type)
    {
        switch (type)
        {
            case MaterialPropertyType::Float:   return "MaterialPropertyType::Float";
            case MaterialPropertyType::Vector:  return "MaterialPropertyType::Vector";
            case MaterialPropertyType::Color:   return "MaterialPropertyType::Color";
            case MaterialPropertyType::Texture: return "MaterialPropertyType::Texture";
            default:
                return "MaterialPropertyType::Unknown";
        }
    }

    struct MaterialProperty
    {
        std::string Key;
        MaterialPropertyType Type = MaterialPropertyType::Unknown;
        std::variant<float, Vector4D, Color, Ref<Texture>> Value;
    };

    struct OPEN_API Material
    {
        std::string Name;
        Color MainColor;
        const Pipeline* RenderPipeline = nullptr;
        std::unordered_map<std::string, MaterialProperty> Properties;

        [[nodiscard]] float GetFloat(const std::string& name) const;
        [[nodiscard]] Vector4D GetVector(const std::string& name) const;
        [[nodiscard]] Color GetColor(const std::string& name) const;
        [[nodiscard]] Ref<Texture> GetTexture(const std::string& name) const;

        void SetFloat(const std::string& name, const float& value);
        void SetVector(const std::string& name, const Vector4D& vector);
        void SetColor(const std::string& name, const Color& color);
        void SetTexture(const std::string& name, const Ref<Texture>& texture);

        inline bool operator==(const Material& other) const
        {
            return MainColor == other.MainColor;
        }

    private:
        template<typename T>
        T GetProperty(const std::string& name) const;

        template<MaterialPropertyType propType, typename T>
        void SetProperty(const std::string& name, const T& value);
    };

    class OPEN_API MaterialType
    {
    public:
        MaterialType() = default;
        MaterialType(const Material& material) : m_Material(material) {}

        operator Material&() { return m_Material; }
        operator const Material&() const { return m_Material; }

    private:
        friend class MaterialInstance;
        Material m_Material{};
    };

    class OPEN_API MaterialInstance : public Material
    {
    public:
        MaterialInstance() = default;
        MaterialInstance(const Material& material) : Material(material) {}

        MaterialInstance(const Ref<MaterialType>& material)
            : Material(*material), m_Type(material) {}

        // Assigning a material changes the values, but not the type of the instance
        using Material::operator=;

    private:
        Ref<MaterialType> m_Type = nullptr;
    };
}

template<> struct std::hash<OpenGraphics::Material>
{
    size_t operator()(OpenGraphics::Material const& material) const noexcept
    {
        return hash<glm::vec4>()(material.MainColor.toGlmVector());
    }
};

#include "Material.inl"
