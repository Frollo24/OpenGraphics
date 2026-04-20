#include "ogpch.h"
#include "Model.h"
#include "MaterialManager.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/GltfMaterial.h>
#include <assimp/postprocess.h>

#include "OpenEngine/Asset/TextureImporter.h"
#include "OpenEngine/Render/RenderingData.h"

namespace OpenGraphics
{
    struct TextureProperty
    {
        aiTextureType Type = aiTextureType_NONE;
        const char* PropertyName = "";
    };

    static constexpr std::array s_TextureProperties = {
        TextureProperty{aiTextureType_DIFFUSE,           "_DiffuseTexture"},
        TextureProperty{aiTextureType_BASE_COLOR,        "_BaseColorTexture"},
        // Both are the main texture, so each one also fills the other if the file doesn't have it
        TextureProperty{aiTextureType_BASE_COLOR,        "_DiffuseTexture"},
        TextureProperty{aiTextureType_DIFFUSE,           "_BaseColorTexture"},
        TextureProperty{aiTextureType_SPECULAR,          "_SpecularTexture"},
        TextureProperty{aiTextureType_SHININESS,         "_ShininessTexture"},
        TextureProperty{aiTextureType_METALNESS,         "_MetallicTexture"},
        TextureProperty{aiTextureType_DIFFUSE_ROUGHNESS, "_RoughnessTexture"},
        TextureProperty{aiTextureType_NORMALS,           "_NormalTexture"},
        TextureProperty{aiTextureType_HEIGHT,            "_HeightTexture"},
        TextureProperty{aiTextureType_DISPLACEMENT,      "_DisplacementTexture"},
        TextureProperty{aiTextureType_EMISSIVE,          "_EmissiveTexture"},
        TextureProperty{aiTextureType_AMBIENT,           "_AmbientTexture"},
        TextureProperty{aiTextureType_AMBIENT_OCCLUSION, "_OcclusionTexture"},
        TextureProperty{aiTextureType_LIGHTMAP,          "_OcclusionTexture"},  // The one used by glTF
        TextureProperty{aiTextureType_OPACITY,           "_OpacityTexture"},
        TextureProperty{aiTextureType_REFLECTION,        "_ReflectionTexture"},
        TextureProperty{aiTextureType_SHEEN,             "_SheenTexture"},
        TextureProperty{aiTextureType_CLEARCOAT,         "_ClearcoatTexture"},
        TextureProperty{aiTextureType_TRANSMISSION,      "_TransmissionTexture"},
    };
    
    // Handedness of the tangent of each vertex: -1 in the triangles with mirrored texture coordinates, otherwise 1
    // aiMesh::mBitangents can't be used for this. The ones calculated by Assimp point to -V, but the ones that come
    // from the tangents of a glTF file point to +V
    static std::vector<float> CalculateTangentSigns(const aiMesh* mesh)
    {
        std::vector<float> tangentSigns(mesh->mNumVertices, 1.0f);
        if (!mesh->mTextureCoords[0])
            return tangentSigns;

        for (uint32_t i = 0; i < mesh->mNumFaces; i++)
        {
            const aiFace& face = mesh->mFaces[i];
            if (face.mNumIndices != 3)
                continue;

            const aiVector3D& texCoord = mesh->mTextureCoords[0][face.mIndices[0]];
            const aiVector3D edge1 = mesh->mTextureCoords[0][face.mIndices[1]] - texCoord;
            const aiVector3D edge2 = mesh->mTextureCoords[0][face.mIndices[2]] - texCoord;

            // The triangle is counterclockwise in the mesh, so it is mirrored if it is clockwise in the texture
            if (edge1.x * edge2.y - edge1.y * edge2.x < 0.0f)
            {
                for (uint32_t j = 0; j < face.mNumIndices; j++)
                    tangentSigns[face.mIndices[j]] = -1.0f;
            }
        }

        return tangentSigns;
    }

    Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<uint32_t> &indices, const Material& material, const uint32_t materialIndex)
        : m_Vertices(vertices), m_Indices(indices), m_Material(material), m_MaterialIndex(materialIndex),
        m_RenderEntity(RenderEntity(vertices, indices))
    {
    }

    Mesh::Mesh(const Mesh &other)
        : m_Vertices(other.m_Vertices), m_Indices(other.m_Indices), m_Material(other.m_Material), m_MaterialIndex(other.m_MaterialIndex),
        m_RenderEntity(RenderEntity(other.m_Vertices, other.m_Indices))
    {
    }

    Mesh::~Mesh()
    {
        m_Vertices.clear();
        m_Indices.clear();
    }

    Model::Model(const std::string& path)
        : m_Path(path)
    {
        Assimp::Importer import;
        const aiScene* scene = import.ReadFile(path,
            aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace |
            aiProcess_RemoveRedundantMaterials);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            Logger::Error("ASSIMP: {}", import.GetErrorString());
            return;
        }

        LoadMaterials(scene);
        LoadMeshes(scene);
    }

    Model::~Model()
    {
        m_Meshes.clear();
    }

    void Model::LoadMeshes(const aiScene* scene)
    {
        m_Meshes.reserve(scene->mNumMeshes);
        for (size_t i = 0; i < scene->mNumMeshes; i++)
        {
            const aiMesh* mesh = scene->mMeshes[i];
            m_Meshes.push_back(ProcessMesh(mesh, scene));
        }
    }

    Mesh Model::ProcessMesh(const aiMesh* mesh, const aiScene* scene) const
    {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        const std::vector<float> tangentSigns = CalculateTangentSigns(mesh);

        for (int i = 0; i < mesh->mNumVertices; i++) {
            Vertex vertex;

            Vector3D position;
            position.x = mesh->mVertices[i].x;
            position.y = mesh->mVertices[i].y;
            position.z = mesh->mVertices[i].z;
            vertex.Position = position;

            Vector3D normal;
            normal.x = mesh->mNormals[i].x;
            normal.y = mesh->mNormals[i].y;
            normal.z = mesh->mNormals[i].z;
            vertex.Normal = normal;

            if (mesh->mTangents)
            {
                Vector4D tangent;
                tangent.x = mesh->mTangents[i].x;
                tangent.y = mesh->mTangents[i].y;
                tangent.z = mesh->mTangents[i].z;
                tangent.w = tangentSigns[i];
                vertex.Tangent = tangent;

                Vector3D bitangent;
                bitangent.x = mesh->mBitangents[i].x;
                bitangent.y = mesh->mBitangents[i].y;
                bitangent.z = mesh->mBitangents[i].z;
                vertex.Bitangent = bitangent;
            }

            if (mesh->mTextureCoords[0])
            {
                Vector2D texCoord;
                texCoord.x = mesh->mTextureCoords[0][i].x;
                texCoord.y = mesh->mTextureCoords[0][i].y;
                vertex.TexCoord = texCoord;
            }

            vertices.push_back(vertex);
        }

        for (uint32_t i = 0; i < mesh->mNumFaces; i++)
        {
            const aiFace face = mesh->mFaces[i];
            for (uint32_t j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        const Material& material = *m_Materials[mesh->mMaterialIndex];
        return Mesh(vertices, indices, material, mesh->mMaterialIndex);
    }

    void Model::LoadMaterials(const aiScene* scene)
    {
        m_Materials.reserve(scene->mNumMaterials);

        for (size_t i = 0; i < scene->mNumMaterials; i++)
        {
            const aiMaterial* material = scene->mMaterials[i];
            const bool isDefault = material->GetName() == aiString(AI_DEFAULT_MATERIAL_NAME);

            const std::string key = std::format("{}#{}", m_Path, i);
            m_Materials.push_back(MaterialManager::GetOrCreate(key,
                isDefault ? ProcessDefaultMaterial(material, scene) : ProcessMaterial(material, scene)));
        }
    }

    Material Model::ProcessMaterial(const aiMaterial* material, const aiScene* scene) const
    {
        Material modelMaterial{};
        modelMaterial.Name = material->GetName().C_Str();

        aiShadingMode shadingMode = aiShadingMode_Unlit;
        ai_int shadingModeInt = 0;
        material->Get(AI_MATKEY_SHADING_MODEL, shadingModeInt);
        shadingMode = static_cast<aiShadingMode>(shadingModeInt);

        switch (shadingMode)
        {
            case aiShadingMode_PBR_BRDF: {
                aiColor3D baseColor (0.f,0.f,0.f), emissiveColor (0.f, 0.f, 0.f);
                float metallic = 0.0f, roughness = 0.5f, occlusionStrength = 1.0f, emissiveIntensity = 1.0f, ior = 1.5f;
                material->Get(AI_MATKEY_BASE_COLOR, baseColor);
                material->Get(AI_MATKEY_METALLIC_FACTOR, metallic);
                material->Get(AI_MATKEY_ROUGHNESS_FACTOR, roughness);
                material->Get(AI_MATKEY_GLTF_TEXTURE_STRENGTH(aiTextureType_LIGHTMAP, 0), occlusionStrength);
                material->Get(AI_MATKEY_COLOR_EMISSIVE, emissiveColor);
                material->Get(AI_MATKEY_EMISSIVE_INTENSITY, emissiveIntensity);
                material->Get(AI_MATKEY_REFRACTI, ior);
                modelMaterial.RenderPipeline = &RenderingData::GetPipeline(ShadingModel::DisneyBeckmann);
                modelMaterial.MainColor = Color(baseColor.r, baseColor.g, baseColor.b);
                modelMaterial.SetFloat("_Metallic", metallic);
                modelMaterial.SetFloat("_Roughness", roughness);
                modelMaterial.SetFloat("_OcclusionStrength", occlusionStrength);
                // The value that gives the same F0 as the index of refraction: 0.16 * reflectance^2 = ((ior - 1) / (ior + 1))^2
                modelMaterial.SetFloat("_Reflectance", std::abs(ior - 1.0f) / (0.4f * (ior + 1.0f)));
                modelMaterial.SetColor("_EmissiveColor", Color(emissiveColor.r, emissiveColor.g, emissiveColor.b, emissiveIntensity));
                break;
            }
            case aiShadingMode_Gouraud:
            case aiShadingMode_Phong:
            case aiShadingMode_Blinn: {
                aiColor3D diffuse{}, specular{}, emissive{};
                float shininess = 0.0f;
                material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
                material->Get(AI_MATKEY_COLOR_SPECULAR, specular);
                material->Get(AI_MATKEY_COLOR_EMISSIVE, emissive);
                material->Get(AI_MATKEY_SHININESS, shininess);
                modelMaterial.RenderPipeline = &RenderingData::GetPipeline(ShadingModel::BlinnPhong);
                modelMaterial.MainColor = Color(diffuse.r, diffuse.g, diffuse.b);
                modelMaterial.SetColor("_SpecularColor", Color(specular.r, specular.g, specular.b));
                modelMaterial.SetColor("_EmissiveColor", Color(emissive.r, emissive.g, emissive.b));
                modelMaterial.SetFloat("_Shininess", shininess);
                break;
            }
            case aiShadingMode_Unlit:
            default:
                aiColor3D matColor (0.f,0.f,0.f);
                material->Get(AI_MATKEY_COLOR_DIFFUSE, matColor);
                modelMaterial.MainColor = Color(matColor.r, matColor.g, matColor.b);
        }

        LoadTextures(material, scene, modelMaterial);
        return modelMaterial;
    }

    Material Model::ProcessDefaultMaterial(const aiMaterial* material, const aiScene* scene) const
    {
        Material defaultMaterial{};
        defaultMaterial.Name = AI_DEFAULT_MATERIAL_NAME;
        aiShadingMode shadingMode = aiShadingMode_Unlit;
        material->Get(AI_MATKEY_SHADING_MODEL, shadingMode);

        switch (shadingMode)
        {
            case aiShadingMode_PBR_BRDF: {
                aiColor3D baseColor (0.f,0.f,0.f);
                material->Get(AI_MATKEY_BASE_COLOR, baseColor);
                defaultMaterial.MainColor = Color(baseColor.r, baseColor.g, baseColor.b);
                defaultMaterial.SetFloat("_Metallic", 0.0f);
                defaultMaterial.SetFloat("_Roughness", 0.5f);
                break;
            }
            case aiShadingMode_Gouraud:
            case aiShadingMode_Phong:
            case aiShadingMode_Blinn:
            case aiShadingMode_Unlit:
            default:
                aiColor3D diffuse (0.f,0.f,0.f);
                material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
                defaultMaterial.MainColor = Color(diffuse.r, diffuse.g, diffuse.b);
        }

        return defaultMaterial;
    }

    void Model::LoadTextures(const aiMaterial* material, const aiScene* scene, Material& modelMaterial) const
    {
        for (const auto& [type, propertyName] : s_TextureProperties)
        {
            aiString file;
            if (modelMaterial.Properties.contains(propertyName) || material->GetTexture(type, 0, &file) != aiReturn_SUCCESS)
                continue;

            if (const Ref<Texture> texture = LoadTexture(file.C_Str(), scene))
                modelMaterial.SetTexture(propertyName, texture);
        }
    }

    Ref<Texture> Model::LoadTexture(std::string file, const aiScene* scene) const
    {
        std::ranges::replace(file, '\\', '/');
        const std::filesystem::path texturePath = std::filesystem::path{m_Path}.parent_path() / file;

        // Load texture
        const auto textureData = TextureImporter::LoadImage(texturePath.lexically_normal().generic_string());
        if (!textureData.Data)
        {
            Logger::Error("Texture {} couldn't be loaded", texturePath.lexically_normal().generic_string());
            return nullptr;
        }

        const TextureDescription desc {
            .ImageExtent = {textureData.Width, textureData.Height},
            .ImageType = ImageType::Image2D,
            .ImageFormat = textureData.Format,
            .GenerateMipmaps = true
        };

        Ref<Texture> texture = CreateRef<Texture>(desc);
        texture->SetData(textureData.Data);

        TextureImporter::FreeImageData(textureData.Data);
        return texture;
    }
}
