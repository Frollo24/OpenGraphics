#pragma once

#include "OpenEngine/Core/Base.h"
#include "OpenEngine/Elements/Material.h"
#include "OpenEngine/Render/RenderEntity.h"

#include <assimp/scene.h>

namespace OpenGraphics
{
    class OPEN_API Mesh
    {
    public:
        Mesh(const std::vector<Vertex>& vertices, const std::vector<Index>& indices, const Material& material, uint32_t materialIndex);
        Mesh(const Mesh& other);
        ~Mesh();

        [[nodiscard]] inline const std::vector<Vertex>& GetVertices() const { return m_Vertices; }
        [[nodiscard]] inline const std::vector<Index>& GetIndices() const { return m_Indices; }
        [[nodiscard]] inline const Material& GetMaterial() const { return m_Material; }
        [[nodiscard]] inline uint32_t GetMaterialIndex() const { return m_MaterialIndex; }
        [[nodiscard]] inline const RenderEntity& GetRenderEntity() const { return m_RenderEntity; }

        inline void Render() const { m_RenderEntity.Render(); }

    private:
        std::vector<Vertex> m_Vertices;
        std::vector<Index> m_Indices;
        Material m_Material;  // Values read from the file
        uint32_t m_MaterialIndex;  // Position of its instance in the materials of the model
        RenderEntity m_RenderEntity;
    };

    class OPEN_API Model
    {
    public:
        Model(const std::string& path);
        ~Model();

        // Const functions
        [[nodiscard]] inline const std::vector<Mesh>& GetMeshes() const { return m_Meshes; }
        [[nodiscard]] inline const Mesh& GetMesh(const uint32_t index) const { return m_Meshes[index]; }
        [[nodiscard]] inline const std::vector<Ref<MaterialInstance>>& GetMaterials() const { return m_Materials; }
        [[nodiscard]] inline BorrowRef<MaterialInstance> GetMaterial(const uint32_t index) const { return m_Materials[index]; }

        // Non-Const functions
        [[nodiscard]] inline const Mesh& GetMesh(const uint32_t index) { return m_Meshes[index]; }
        [[nodiscard]] inline Ref<MaterialInstance>& GetMaterial(const uint32_t index) { return m_Materials[index]; }


    private:
        void LoadMeshes(const aiScene* scene);
        Mesh ProcessMesh(const aiMesh* mesh, const aiScene* scene) const;

        void LoadMaterials(const aiScene* scene);
        Material ProcessMaterial(const aiMaterial* material, const aiScene* scene) const;
        Material ProcessDefaultMaterial(const aiMaterial* material, const aiScene* scene) const;

        void LoadTextures(const aiMaterial* material, const aiScene* scene, Material& modelMaterial) const;
        Ref<Texture> LoadTexture(std::string file, const aiScene* scene) const;

    private:
        std::string m_Path;
        std::vector<Mesh> m_Meshes;
        std::vector<Ref<MaterialInstance>> m_Materials;
    };
}
