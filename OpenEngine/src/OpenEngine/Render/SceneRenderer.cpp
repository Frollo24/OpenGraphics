#include "ogpch.h"
#include "SceneRenderer.h"

#include "OpenEngine/Scene/CameraComponent.h"
#include "OpenEngine/Scene/LightComponent.h"
#include "OpenEngine/Render/RenderCommand.h"
#include "OpenEngine/Render/RenderingData.h"

namespace OpenGraphics
{
    static const Pipeline& GetMaterialPipeline(const Material& material)
    {
        return material.RenderPipeline ? *material.RenderPipeline : RenderingData::GetGameObjectsPipeline();
    }

    SceneRenderer::SceneRenderer(const Scene* scene, const bool leftHanded)
        : m_Scene(const_cast<Scene*>(scene)), m_IsLeftHanded(leftHanded)
    {

    }

    std::vector<const RenderCamera*> SceneRenderer::GetCameras() const
    {
        std::vector<const RenderCamera*> cameras;

        const bool hasEditorCamera = m_EditorCamera != nullptr;
        if (hasEditorCamera)
            cameras.reserve(m_Scene->GetGameObjects().size() + 1);
        else
            cameras.reserve(m_Scene->GetGameObjects().size());

        if (hasEditorCamera)
            cameras.push_back(m_EditorCamera);

        for (const auto& gameObject : m_Scene->GetGameObjects())
        {
            if (const auto& camera = gameObject->GetComponent<CameraComponent>())
            {
                cameras.push_back(camera->GetSceneCamera());
            }
        }

        return cameras;
    }

    LightsData SceneRenderer::GetLightsData() const
    {
        LightsData lightsData{};

        // TODO: iterate registered lights once components have a reliable lifecycle
        for (const auto& gameObject : m_Scene->GetGameObjects())
        {
            const auto& light = gameObject->GetComponent<LightComponent>();
            if (!light)
                continue;

            const auto& [color, intensity, radius, innerAngle, outerAngle, unit, type] = light->GetLightData();
            const Vector3D lightColor = Vector3D(color.r, color.g, color.b);

            // NOTE: the uniform buffer has a fixed size, so lights over the maximum are ignored
            switch (type)
            {
                case LightType::Directional:
                    if (lightsData.DirectionalLightCount < MAX_DIRECTIONAL_LIGHTS)
                        lightsData.DirectionalLights[lightsData.DirectionalLightCount++] = {lightColor, intensity, light->GetDirection()};
                    break;
                case LightType::Point:
                    if (lightsData.PointLightCount < MAX_POINT_LIGHTS)
                        lightsData.PointLights[lightsData.PointLightCount++] = {lightColor, intensity, light->GetPosition(), radius};
                    break;
                case LightType::Spot:
                    if (lightsData.SpotLightCount < MAX_SPOT_LIGHTS)
                        lightsData.SpotLights[lightsData.SpotLightCount++] = {
                            lightColor, intensity, light->GetPosition(), radius, light->GetDirection(),
                            0.f, cos(glm::radians(innerAngle * 0.5f)), cos(glm::radians(outerAngle * 0.5f))
                        };
                    break;
                default:
                    break;
            }
        }

        return lightsData;
    }

    void SceneRenderer::BeginRendering(Framebuffer* const renderFramebuffer, const bool recordedRendering)
    {
        if (m_HasStartedRendering)
        {
            OG_ASSERT(false, "Scene Renderer has already started rendering, did you forget to call EndRendering?");
            return;
        }

        m_HasStartedRendering = true;

        m_RenderFramebuffer = renderFramebuffer;

        // TODO: select whether to start direct rendering of recorded rendering (i.e. implement a render queue)
        m_RecordedRendering = recordedRendering;

        const LightsData lightsData = GetLightsData();
        Buffer& lightsDataBuffer = RenderingData::GetUniformBuffer(UBOBindingIndex::LightsData);
        lightsDataBuffer.SetData(0, sizeof(LightsData), &lightsData);
        RenderCommand::BindUniformBuffer(&lightsDataBuffer, static_cast<uint32_t>(UBOBindingIndex::LightsData));
    }

    void SceneRenderer::SetPipeline(const Pipeline& pipeline)
    {
        if (&pipeline == m_SelectedPipeline)
            return;

        m_SelectedPipeline = const_cast<Pipeline*>(&pipeline);
        m_SelectedShader = pipeline.GetShader();
        pipeline.Bind();
    }

    void SceneRenderer::BeginCamera(const RenderCamera& renderCamera)
    {
        m_SelectedCamera = const_cast<RenderCamera*>(&renderCamera);
        m_SelectedPipeline = nullptr;

        CameraData cameraData{};
        cameraData.View = renderCamera.GetView();
        cameraData.Projection = renderCamera.GetProjection();
        cameraData.Position = renderCamera.GetPosition();

        if (m_IsLeftHanded)
        {
            cameraData.View.Scale(Vector3D(1, 1, -1));
            cameraData.Position.z *= -1;
        }
        cameraData.ViewProjection = cameraData.Projection * cameraData.View;

        Buffer& cameraDataBuffer = RenderingData::GetUniformBuffer(UBOBindingIndex::CameraData);
        cameraDataBuffer.SetData(0, sizeof(CameraData), &cameraData);
        RenderCommand::BindUniformBuffer(&cameraDataBuffer, static_cast<uint32_t>(UBOBindingIndex::CameraData));
    }

    void SceneRenderer::EndCamera()
    {
        m_SelectedCamera = nullptr;
    }

    void SceneRenderer::EndRendering()
    {
        if (!m_HasStartedRendering)
        {
            OG_ASSERT(false, "Scene Renderer hasn't started rendering, did you forget to call BeginRendering?");
            return;
        }

        m_HasStartedRendering = false;

        if (m_RecordedRendering)
        {
            // TODO: submit commands if recorded rendering was started
        }

        if (m_RenderFramebuffer)
        {
            // Not rendering into the default framebuffer, so we copy the result
            // to this framebuffer

            const uint32_t width = m_RenderFramebuffer->GetDescription().Width;
            const uint32_t height = m_RenderFramebuffer->GetDescription().Height;

            RenderCommand::BeginRenderPass(m_RenderFramebuffer);
            RenderCommand::SetViewport(0, 0, width, height);
            RenderCommand::EndRenderPass();
        }
    }

    void SceneRenderer::DrawModel(const Model& model, const Transform& transform)
    {
        // PrepareTransform(transform);

        const Pipeline* preparedPipeline = nullptr;
        const Material* preparedMaterial = nullptr;
        for (const auto& mesh : model.GetMeshes())
        {
            if (const Material* material = model.GetMaterial(mesh.GetMaterialIndex()).Get();
                material != preparedMaterial)
            {
                if (const Pipeline* pipeline = &GetMaterialPipeline(*material); pipeline != preparedPipeline)
                {
                    SetPipeline(*pipeline);
                    PrepareTransform(transform);
                    preparedPipeline = pipeline;
                }

                PrepareMaterial(*material);
                preparedMaterial = material;
            }

            mesh.Render();
        }
    }

    void SceneRenderer::DrawMesh(const Mesh& mesh, const Transform& transform, const Material& material)
    {
        SetPipeline(GetMaterialPipeline(material));
        PrepareTransform(transform);
        PrepareMaterial(material);
        mesh.Render();
    }

    void SceneRenderer::PrepareTransform(const Transform& transform) const
    {
        Matrix4x4 model = transform.GetModelMatrix();
        Matrix4x4 view = m_SelectedCamera->GetView();
        const Matrix4x4 proj = m_SelectedCamera->GetProjection();

        if (m_IsLeftHanded)
        {
            model.Scale(Vector3D(1, 1, -1));
            view.Scale(Vector3D(1, 1, -1));
        }

        const Matrix4x4 modelView = view * model;
        const Matrix4x4 modelViewProj = proj * view * model;
        const Matrix4x4 normal = model.Inverse().Transpose();
        const Matrix4x4 normalView = modelView.Inverse().Transpose();
        const Matrix4x4 normalViewProj = modelViewProj.Inverse().Transpose();

        m_SelectedShader->SetMat4("u_Model", model);
        m_SelectedShader->SetMat4("u_ModelView", modelView);
        m_SelectedShader->SetMat4("u_ModelViewProj", modelViewProj);
        m_SelectedShader->SetMat4("u_Normal", normal);
        m_SelectedShader->SetMat4("u_NormalView", normalView);
        m_SelectedShader->SetMat4("u_NormalViewProj", normalViewProj);
    }

    void SceneRenderer::PrepareMaterial(const Material& material) const
    {
        const Color mainColor = material.MainColor;
        const Color specularColor = material.GetColor("_SpecularColor");
        const Color emissiveColor = material.GetColor("_EmissiveColor");

        const float metallic = material.GetFloat("_Metallic");
        const float roughness = material.GetFloat("_Roughness");

        // NOTE: This should be a property of any material instance
        RenderingData::GetWhiteTexture()->BindTextureUnit(0);
        RenderingData::GetWhiteTexture()->BindTextureUnit(1);
        RenderingData::GetWhiteTexture()->BindTextureUnit(2);

        m_SelectedShader->SetColor("u_MainColor", mainColor);
        m_SelectedShader->SetColor("u_Material.diffuseColor", mainColor);
        m_SelectedShader->SetColor("u_Material.specularColor", specularColor);
        m_SelectedShader->SetColor("u_Material.emissiveColor", emissiveColor);
        m_SelectedShader->SetColor("u_Material.baseColor", mainColor);
        m_SelectedShader->SetFloat("u_Material.metallic", metallic);
        m_SelectedShader->SetFloat("u_Material.roughness", roughness);
    }
}
