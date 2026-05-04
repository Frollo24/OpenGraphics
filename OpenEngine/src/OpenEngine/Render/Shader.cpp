#include "ogpch.h"
#include "Shader.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include "Common.h"
#include "VertexArray.h"

namespace OpenGraphics
{
    static GLenum ShaderTypeToGLenum(const ShaderType type)
	{
		switch (type)
		{
			using enum OpenGraphics::ShaderType;
			case None:     return 0;
			case Vertex:   return GL_VERTEX_SHADER;
			case Fragment: return GL_FRAGMENT_SHADER;

			default:
				return 0;
		}
	}

	static std::string_view ShaderTypeToString(const ShaderType type)
	{
    	switch (type)
    	{
    		using enum OpenGraphics::ShaderType;
    		case None:     return "None Shader";
    		case Vertex:   return "Vertex Shader";
    		case Fragment: return "Fragment Shader";

    		default:
    			return "";
    	}
    }

	static ShaderDataType GLenumToShaderDataType(const GLenum type)
    {
	    switch (type)
	    {
	    	case GL_FLOAT:      return ShaderDataType::Float;
	    	case GL_FLOAT_VEC4: return ShaderDataType::Float4;

	    	default:
	    		return ShaderDataType::None;
	    }
    }

	static ShaderPropertyValue GetDefaultPropertyValue(const std::string& propertyName)
    {
	    if (propertyName == "_Reflectance") return 0.5f;

    	return {};
    }

	static std::string ReadFile(const std::string& filepath)
	{
		std::string result;
		std::ifstream in(filepath, std::ios::in); // ifstream closes itself due to RAII
		if (in)
		{
			in.seekg(0, std::ios::end);
			std::streamsize size = in.tellg();
			if (size != -1)
			{
				result.resize(size);
				in.seekg(0, std::ios::beg);
				in.read(&result[0], size);
			}
			else
			{
				Logger::Error("Could not read from file '{0}'", filepath);
			}
		}
		else
		{
			Logger::Error("Could not open file '{0}'", filepath);
		}

		return result;
	}

	static std::string PreProcess(const std::string& source)
	{
	    const char* SHADER_INCLUDE_PATH = "../OpenEngine/shaders/";

    	std::stringstream stream(source);
    	std::stringstream finalSource;
    	std::string line;

    	while (getline(stream, line))
    	{
    		if (line.find("#include") != std::string::npos)
    		{
    			std::string file = line.substr(line.find_first_of('"') + 1);
    			file = file.substr(0, file.length() - 1);
				const std::string includedFile = ReadFile(SHADER_INCLUDE_PATH + file);

    			const std::string versionLine = includedFile.substr(0, includedFile.find_first_of('\n') + 1);
    			const std::string includedSource = includedFile.substr(versionLine.length());

    			const std::string preprocessedSource = PreProcess(includedSource.substr(0, includedSource.find_first_of('\0')));

    			finalSource << preprocessedSource << '\n';
    		}
    		else
    		{
    			finalSource << line << '\n';
    		}
    	}

    	return finalSource.str();
    }

	static std::string AddDefines(const std::string& source, const std::vector<ShaderDefine>& shaderDefines)
    {
	    std::stringstream definesSource;
    	for (const auto& [name, value] : shaderDefines)
    		definesSource << "#define " << name << ' ' << value << '\n';

    	const size_t versionLineEnd = source.find('\n', source.find("#version"));
    	OG_ASSERT(versionLineEnd != std::string::npos, "Shader without #version!");

    	std::string result = source;
    	result.insert(versionLineEnd + 1, definesSource.str());
    	return result;
    }

	static GLuint Compile(const ShaderStringMap& shaderSources)
	{
		GLuint program = glCreateProgram();
		std::array<GLuint, static_cast<int>(ShaderType::Count) - 1> glShaderIDs{};  // ShaderType::None is also a shader type
		int shaderIndex = 0;
		for (const auto& [type, source] : shaderSources) {
			if (type == ShaderType::None) continue;

			const GLenum shaderType = ShaderTypeToGLenum(type);

			const GLuint shaderID = glCreateShader(shaderType);
			const char* c_source = source.c_str();
			glShaderSource(shaderID, 1, &c_source, 0);
			glCompileShader(shaderID);

			GLint isCompiled = 0;
			glGetShaderiv(shaderID, GL_COMPILE_STATUS, &isCompiled);
			if (isCompiled == GL_FALSE)
			{
				GLint maxLength = 0;
				glGetShaderiv(shaderID, GL_INFO_LOG_LENGTH, &maxLength);

				if (maxLength != 0)
				{
					std::vector<GLchar> infoLog(maxLength);
					glGetShaderInfoLog(shaderID, maxLength, &maxLength, &infoLog[0]);
					Logger::Error("{0} compilation failure:\n{1}", ShaderTypeToString(type), infoLog.data());
					OG_ASSERT(false, "Shader compilation failure!");
				}

				glDeleteShader(shaderID);
				continue;
			}

			glAttachShader(program, shaderID);
			glShaderIDs[shaderIndex++] = shaderID;
		}

		glLinkProgram(program);

		GLint isLinked = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &isLinked);
		if (isLinked == GL_FALSE)
		{
			GLint maxLength = 0;
			glGetProgramiv(program, GL_INFO_LOG_LENGTH, &maxLength);

			if (maxLength != 0)
			{
				std::vector<GLchar> infoLog(maxLength);
				glGetProgramInfoLog(program, maxLength, &maxLength, &infoLog[0]);
				Logger::Error("Shader linkage failure:\n{0}", infoLog.data());
				OG_ASSERT(false, "Shader linkage failure!");
			}

			for (const GLuint& id : glShaderIDs)
			{
				glDetachShader(program, id);
				glDeleteShader(id);
			}

			glDeleteProgram(program);
			program = 0;
		}

		for (const GLuint& id : glShaderIDs)
		{
			glDetachShader(program, id);
			glDeleteShader(id);
		}

		return program;
	}

    Shader::Shader(const std::vector<ShaderSpecs> &shaderFiles, const std::vector<ShaderDefine> &shaderDefines)
    {
    	ShaderStringMap sources{};
    	sources.reserve(shaderFiles.size());
    	for (const auto& [filepath, shaderType] : shaderFiles)
    	{
    		const std::string text = ReadFile(filepath);
    		const std::string preprocessed = PreProcess(text);
    		const std::string source = AddDefines(preprocessed, shaderDefines);
    		sources[shaderType] = source;
    	}
    	m_RendererID = Compile(sources);
    	FindMaterialUniforms();
    	FindTransformUniforms();
    }

    Shader::~Shader()
	{
    	glDeleteProgram(m_RendererID);
    }

    void Shader::FindMaterialUniforms()
	{
    	constexpr std::string_view MATERIAL_PREFIX = "u_Material.";

    	GLint uniformCount = 0;
    	glGetProgramiv(m_RendererID, GL_ACTIVE_UNIFORMS, &uniformCount);
    	for (GLint i = 0; i < uniformCount; i++)
    	{
    		std::array<GLchar, 128> uniform{};
    		GLint size = 0;
    		GLenum type = 0;
    		glGetActiveUniform(m_RendererID, i, static_cast<GLsizei>(uniform.size()),
    			nullptr, &size, &type, uniform.data());

    		const std::string name = uniform.data();
    		if (type == GL_SAMPLER_2D)
    		{
				GLint textureUnit = 0;
    			glGetUniformiv(m_RendererID, GetUniformLocation(name), &textureUnit);

    			// The textures of the engine are not properties of the material
    			if (textureUnit >= MAX_MATERIAL_TEXTURES)
    				continue;

    			// Removes the 'u' prefix, so u_SpecularTexture becomes _SpecularTexture
    			m_MaterialTextures.push_back({name.substr(1), static_cast<uint32_t>(textureUnit)});
    		}
    		else if (name.starts_with(MATERIAL_PREFIX))
    		{
    			const ShaderDataType propertyType = GLenumToShaderDataType(type);
    			if (propertyType == ShaderDataType::None)
    			{
    				Logger::Warn("{} has a type that materials don't support", name);
    				continue;
    			}

				// u_Material.specularColor -> _SpecularColor
				std::string propertyName = "_" + name.substr(MATERIAL_PREFIX.size());
    			propertyName[1] = static_cast<char>(std::toupper(propertyName[1]));
    			m_MaterialProperties.push_back({name, propertyName, propertyType, GetDefaultPropertyValue(propertyName)});
    		}
    	}
    }

    void Shader::FindTransformUniforms()
	{
    	for (const std::string& name : {"u_Model", "u_ModelView", "u_ModelViewProj", "u_Normal", "u_NormalView", "u_NormalViewProj"})
    		m_HasLooseTransform |= GetUniformLocation(name) != -1;
    }

    GLint Shader::GetUniformLocation(const std::string& name) const
    {
    	if (const auto locationCache = m_UniformLocationCache.find(name);
			locationCache != m_UniformLocationCache.end()) return locationCache->second;

    	const GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    	m_UniformLocationCache[name] = location;
    	return location;
    }

	void Shader::SetFloat(const std::string &name, const float &value) const
	{
    	const GLint location = GetUniformLocation(name);
    	glProgramUniform1f(m_RendererID, location, value);
    }

	void Shader::SetFloat3(const std::string &name, const Vector3D &value) const
	{
    	const GLint location = GetUniformLocation(name);
    	glProgramUniform3f(m_RendererID, location, value.x, value.y, value.z);
    }

    void Shader::SetFloat4(const std::string& name, const Vector4D& value) const
	{
    	const GLint location = GetUniformLocation(name);
    	glProgramUniform4f(m_RendererID, location, value.x, value.y, value.z, value.w);
    }

	void Shader::SetColor(const std::string& name, const Color& color) const
	{
    	const GLint location = GetUniformLocation(name);
    	glProgramUniform4f(m_RendererID, location, color.r, color.g, color.b, color.a);
    }

    void Shader::SetMat4(const std::string& name, const Matrix4x4& matrix) const
	{
    	const GLint location = GetUniformLocation(name);
    	glProgramUniformMatrix4fv(m_RendererID, location, 1, GL_FALSE, glm::value_ptr(matrix.toGlmMatrix()));
    }
}
