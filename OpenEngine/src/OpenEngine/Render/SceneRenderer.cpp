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

        // Recorded rendering groups the meshes of each camera by pipeline and material (see FlushRenderQueue), and
        // direct rendering draws each model immediately
        m_RecordedRendering = recordedRendering;

        const LightsData lightsData = GetLightsData();
        Buffer& lightsDataBuffer = RenderingData::GetUniformBuffer(UBOBindingIndex::LightsData);
        lightsDataBuffer.SetData(0, sizeof(LightsData), &lightsData);
        RenderCommand::BindUniformBuffer(&lightsDataBuffer, static_cast<uint32_t>(UBOBindingIndex::LightsData));

        // No material can use the units of the engine, so these textures stay bound for every camera and pipeline
        RenderingData::GetSkyboxCubemapTexture()->BindTextureUnit(static_cast<uint32_t>(TextureBindingIndex::Skybox));
        RenderingData::GetPreintegratedFGTexture()->BindTextureUnit(static_cast<uint32_t>(TextureBindingIndex::PreintegratedFG));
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

        // Vertical direction of the rendered textures
        cameraData.ProjectionParameters.x = 1.0f;

        // Near & far plane, with a clip space depth from -1 to 1
        const float depthScale = cameraData.Projection.columns[2].z;
        const float depthOffset = cameraData.Projection.columns[3].z;
        const bool isOrthographic = cameraData.Projection.columns[2].w == 0.0f;
        const float nearPlane = isOrthographic ? (depthOffset + 1.0f) / depthScale : depthOffset / (depthScale - 1.0f);
        const float farPlane = isOrthographic ? (depthOffset - 1.0f) / depthScale : depthOffset / (depthScale + 1.0f);
        cameraData.ProjectionParameters.y = nearPlane;
        cameraData.ProjectionParameters.z = farPlane;

        // Inverse of far plane
        cameraData.ProjectionParameters.w = 1 / farPlane;

        Buffer& cameraDataBuffer = RenderingData::GetUniformBuffer(UBOBindingIndex::CameraData);
        cameraDataBuffer.SetData(0, sizeof(CameraData), &cameraData);
        RenderCommand::BindUniformBuffer(&cameraDataBuffer, static_cast<uint32_t>(UBOBindingIndex::CameraData));

        // Its data is uploaded per object, in PrepareTransform
        const Buffer& transformDataBuffer = RenderingData::GetUniformBuffer(UBOBindingIndex::TransformData);
        RenderCommand::BindUniformBuffer(&transformDataBuffer, static_cast<uint32_t>(UBOBindingIndex::TransformData));
    }

    void SceneRenderer::EndCamera()
    {
        // NOTE: there is only one queue for now, and it is drawn here, after the skybox and the gizmos (the depth test
        // keeps the image right). With several types of queues (Background, Opaque, Transparent, Overlay...), each one
        // will be flushed at its own moment of the camera, and this flush will draw the ones which are left
        FlushRenderQueue();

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
            // TODO: flush here only the types of queues which don't depend on a camera (e.g. screen space UI).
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
        if (m_RecordedRendering)
            SubmitModel(model, transform);
        else
            DrawModelImmediate(model, transform);
    }

    void SceneRenderer::DrawMesh(const Mesh& mesh, const Transform& transform, const Material& material)
    {
        if (m_RecordedRendering)
            SubmitMesh(mesh, transform, material);
        else
            DrawMeshImmediate(mesh, transform, material);
    }

    void SceneRenderer::FlushRenderQueue()
    {
        m_RenderQueue.Sort();

        const Pipeline* preparedPipeline = nullptr;
        const Material* preparedMaterial = nullptr;
        const Transform* preparedTransform = nullptr;

        for (const RenderSubmission& submission : m_RenderQueue.GetSubmissions())
        {
            const bool pipelineChanged = submission.ObjectPipeline != preparedPipeline;
            const bool materialChanged = submission.ObjectMaterial != preparedMaterial;
            const bool transformChanged = submission.ObjectTransform != preparedTransform;

            if (pipelineChanged)
            {
                SetPipeline(*submission.ObjectPipeline);
                preparedPipeline = submission.ObjectPipeline;
            }

            if (pipelineChanged || materialChanged)
            {
                PrepareMaterial(*submission.ObjectMaterial);
                preparedMaterial = submission.ObjectMaterial;
            }

            if (transformChanged)
            {
                PrepareTransform(*submission.ObjectTransform);
                preparedTransform = submission.ObjectTransform;
            }

            if (pipelineChanged || transformChanged)
                PrepareLooseTransform(*submission.ObjectTransform);

            submission.ObjectMesh->Render();
        }

        m_RenderQueue.Clear();
    }

    void SceneRenderer::DrawModelImmediate(const Model& model, const Transform& transform)
    {
        PrepareTransform(transform);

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
                    // Every time the pipeline changes, the new shader needs the loose uniforms again
                    PrepareLooseTransform(transform);
                    preparedPipeline = pipeline;
                }

                PrepareMaterial(*material);
                preparedMaterial = material;
            }

            mesh.Render();
        }
    }

    void SceneRenderer::DrawMeshImmediate(const Mesh& mesh, const Transform& transform, const Material& material)
    {
        SetPipeline(GetMaterialPipeline(material));
        PrepareTransform(transform);
        PrepareLooseTransform(transform);
        PrepareMaterial(material);
        mesh.Render();
    }

    void SceneRenderer::SubmitModel(const Model& model, const Transform& transform)
    {
        for (const auto& mesh : model.GetMeshes())
            SubmitMesh(mesh, transform, *model.GetMaterial(mesh.GetMaterialIndex()));
    }

    void SceneRenderer::SubmitMesh(const Mesh& mesh, const Transform& transform, const Material& material)
    {
        OG_ASSERT(m_SelectedCamera != nullptr, "Meshes can only be drawn between BeginCamera and EndCamera");
        m_RenderQueue.Submit({&GetMaterialPipeline(material), &material, &transform, &mesh});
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

        TransformData transformData{};
        transformData.Model = model;
        transformData.ModelView = modelView;
        transformData.ModelViewProj = modelViewProj;
        transformData.Normal = normal;
        transformData.NormalView = normalView;
        transformData.NormalViewProj = normalViewProj;

        RenderingData::GetUniformBuffer(UBOBindingIndex::TransformData).SetData(0, sizeof(TransformData), &transformData);
    }

    void SceneRenderer::PrepareLooseTransform(const Transform& transform) const
    {
        if (!m_SelectedShader->HasLooseTransform())
            return;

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
        for (const auto& [uniformName, propertyName, type, defaultValue] : m_SelectedShader->GetMaterialProperties())
        {
            // NOTE: a property that the material doesn't have is uploaded with its default value. If it was skipped, the
            // shader would keep the value of the last material that used it
            switch (type)
            {
                case ShaderDataType::Float:
                    m_SelectedShader->SetFloat(uniformName,
                        material.Properties.contains(propertyName) ? material.GetFloat(propertyName) : GetValueOrZero<float>(defaultValue));
                    break;
                case ShaderDataType::Float4:
                    if (const auto property = material.Properties.find(propertyName);
                        property != material.Properties.end() && property->second.Type == MaterialPropertyType::Vector)
                        m_SelectedShader->SetFloat4(uniformName, material.GetVector(propertyName));
                    else
                        m_SelectedShader->SetColor(uniformName, material.GetColor(propertyName));
                    break;
                default:
                    break;
            }
        }

        // The main color is not a property, and each shading model gives it a different name
        m_SelectedShader->SetColor("u_MainColor", material.MainColor);
        m_SelectedShader->SetColor("u_Material.diffuseColor", material.MainColor);
        m_SelectedShader->SetColor("u_Material.baseColor", material.MainColor);

        for (const auto& [propertyName, textureUnit] : m_SelectedShader->GetMaterialTextures())
        {
            const Ref<Texture> texture = material.GetTexture(propertyName);
            (texture ? texture : RenderingData::GetWhiteTexture())->BindTextureUnit(textureUnit);
        }
    }
}
