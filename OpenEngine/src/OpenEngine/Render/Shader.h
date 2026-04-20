#pragma once

#include "OpenEngine/Core/Base.h"
#include "OpenEngine/Math/Color.h"
#include "OpenEngine/Math/Vector4D.h"
#include "OpenEngine/Math/Matrix4x4.h"
#include "OpenEngine/Render/VertexArray.h"

typedef int GLint;

namespace OpenGraphics
{
    enum class ShaderType
    {
        None = 0,
        Vertex,
        Fragment,
        Count
    };

    struct ShaderSpecs
    {
        std::string Filepath;
        ShaderType Type = ShaderType::None;
    };

    struct ShaderDefine
    {
        std::string Name;
        std::string Value;
    };

    // std::monostate means that there is no value, which is read as zero
    using ShaderPropertyValue = std::variant<std::monostate, bool, int, float>;

    template<typename T>
    T GetValueOrZero(const ShaderPropertyValue& propertyValue)
    {
        const T* value = std::get_if<T>(&propertyValue);
        return value ? *value : T{};
    }

    // Member of the "u_Material" uniform, and the material property which gives its value
    struct ShaderProperty
    {
        std::string UniformName;  // Corresponds to (e.g.) u_Material.specularColor
        std::string PropertyName; // Corresponds to (e.g.) _SpecularColor
        ShaderDataType Type = ShaderDataType::None;
        ShaderPropertyValue DefaultValue = {};
    };

    struct ShaderTexture
    {
        std::string PropertyName;
        uint32_t TextureUnit = 0;
    };

    using ShaderStringMap = std::unordered_map<ShaderType, std::string>;

    class OPEN_API Shader
    {
    public:
        Shader(const std::vector<ShaderSpecs>& shaderFiles, const std::vector<ShaderDefine>& shaderDefines = {});
        ~Shader();

        void SetFloat(const std::string& name, const float& value) const;
        void SetFloat3(const std::string& name, const Vector3D& value) const;
        void SetFloat4(const std::string& name, const Vector4D& value) const;
        void SetColor(const std::string& name, const Color& color) const;
        void SetMat4(const std::string& name, const Matrix4x4& matrix) const;

        [[nodiscard]] inline const std::vector<ShaderProperty>& GetMaterialProperties() const { return m_MaterialProperties; }
        [[nodiscard]] inline const std::vector<ShaderTexture>& GetMaterialTextures() const { return m_MaterialTextures; }
        [[nodiscard]] inline uint32_t GetRendererID() const { return m_RendererID; }
        [[nodiscard]] inline bool HasLooseTransform() const { return m_HasLooseTransform; }

    private:
        void FindMaterialUniforms();
        void FindTransformUniforms();
        GLint GetUniformLocation(const std::string& name) const;

    private:
        mutable std::unordered_map<std::string, GLint> m_UniformLocationCache;
        std::vector<ShaderProperty> m_MaterialProperties;
        std::vector<ShaderTexture> m_MaterialTextures;
        uint32_t m_RendererID = 0;
        bool m_HasLooseTransform = false;
    };

}
