#pragma once

#include "OpenEngine/Core/Base.h"
#include "OpenEngine/Elements/Model.h"
#include "OpenEngine/Elements/EditorCamera.h"
#include "OpenEngine/Render/Pipeline.h"
#include "OpenEngine/Render/Framebuffer.h"
#include "OpenEngine/Render/RenderCamera.h"
#include "OpenEngine/Render/RenderQueue.h"
#include "OpenEngine/Scene/Scene.h"

namespace OpenGraphics
{
    class OPEN_API SceneRenderer
    {
    public:
        SceneRenderer(const Scene* scene, bool leftHanded = false);

        [[nodiscard]] std::vector<const RenderCamera*> GetCameras() const;
        [[nodiscard]] LightsData GetLightsData() const;

        void BeginRendering(Framebuffer* renderFramebuffer = nullptr, bool recordedRendering = true);
        void SetPipeline(const Pipeline& pipeline);
        void BeginCamera(const RenderCamera& renderCamera);
        void EndCamera();
        void EndRendering();

        // TODO: implement
        void DrawCube(const Transform& transform);
        void DrawSphere(const Transform& transform);
        void DrawCylinder(const Transform& transform);
        void DrawPlane(const Transform& transform);

        // NOTE: with recorded rendering, these functions only submit the meshes. The parameters are not copied, so they
        // must stay alive and unchanged until the queue is flushed
        void DrawModel(const Model& model, const Transform& transform);
        void DrawMesh(const Mesh& mesh, const Transform& transform, const Material& material);

        void FlushRenderQueue();

        [[nodiscard]] inline const Scene* GetScene() const { return m_Scene; }
        [[nodiscard]] inline bool IsLeftHanded() const { return m_IsLeftHanded; }

        void SetEditorCamera(EditorCamera* camera) { m_EditorCamera = camera; }

    private:
        void DrawModelImmediate(const Model& model, const Transform& transform);
        void DrawMeshImmediate(const Mesh& mesh, const Transform& transform, const Material& material);

        void SubmitModel(const Model& model, const Transform& transform);
        void SubmitMesh(const Mesh& mesh, const Transform& transform, const Material& material);

        void PrepareTransform(const Transform& transform) const;
        void PrepareLooseTransform(const Transform& transform) const;
        void PrepareMaterial(const Material& material) const;

    private:
        Scene* m_Scene = nullptr;
        Ref<Shader> m_SelectedShader = nullptr;
        Pipeline* m_SelectedPipeline = nullptr;
        RenderCamera* m_SelectedCamera = nullptr;
        EditorCamera* m_EditorCamera = nullptr;
        Framebuffer* m_RenderFramebuffer = nullptr;
        RenderQueue m_RenderQueue;
        bool m_HasStartedRendering = false;
        bool m_RecordedRendering = false;
        bool m_IsLeftHanded = false; // NOTE: this could be a parameter for each scene or unique for a project
    };
}