#define OG_ENTRY_POINT
#include <OpenEngine.h>

using namespace OpenGraphics;
using Random = UniformRandom;

#define ROTATE_CAMERA 0

class SandboxApp : public OpenGraphics::Application
{
public:
    SandboxApp() = default;
    ~SandboxApp() = default;

    void Load() override {
        Logger::Trace("Resource loading...");

        float vertexBuffer[] = {
            0.0f,  0.35f, 1.0f, 0.0f, 0.0f,
           -0.3f, -0.25f, 0.0f, 1.0f, 0.0f,
            0.3f, -0.25f, 0.0f, 0.0f, 1.0f,
        };

        Random rng = Random();
        Vector3D vector = Vector3D(rng.NextFloat(), rng.NextFloat(), rng.NextFloat());
        Logger::Trace(vector);

        Logger::Trace(rng.Range(1, 6));
        Logger::Trace(rng.Range(1, 50));

        BufferDescription vertexDescription = {};
        vertexDescription.Type = BufferType::Vertex;
        vertexDescription.Size = sizeof(vertexBuffer);
        vertexDescription.Data = vertexBuffer;
        m_VertexBuffer = new Buffer(vertexDescription);

        m_TriangleVertexAttribBinding = {
            {ShaderDataType::Float2, "aPosition"},
            {ShaderDataType::Float3, "aColor"},
        };

        m_TriangleVertexArray = new VertexArray({m_TriangleVertexAttribBinding});

        ShaderSpecs triangleVertexShader{};
        triangleVertexShader.Filepath = "assets/shaders/TriangleShader.vert";
        triangleVertexShader.Type = ShaderType::Vertex;
        ShaderSpecs triangleFragmentShader{};
        triangleFragmentShader.Filepath = "assets/shaders/TriangleShader.frag";
        triangleFragmentShader.Type = ShaderType::Fragment;
        auto triangleShader = CreateRef<Shader>({triangleVertexShader, triangleFragmentShader});

        PipelineState trianglePipelineState{};
        m_TrianglePipeline = new Pipeline(trianglePipelineState, triangleShader);

        m_EditorCamera = new EditorCamera(Matrix4x4::Perspective(60.0f, 4.0f / 3.0f, 0.3f, 50.0f));
        m_EditorCamera->SetPosition(Vector3D(0.5f, 1.0f, 3.0f));
        m_EditorCamera->SetView(Matrix4x4::LookAt(m_EditorCamera->GetPosition(), Vector3D::zero, Vector3D::up));

        m_Scene = new Scene();

        m_SphereGameObject = new GameObject();
        m_SphereGameObject->GetTransform()->Scale(Vector3D(.75f, .75f, .75f));
        const auto starGameObject = new GameObject(Vector3D(0, 0, 2), m_SphereGameObject->GetTransform());
        starGameObject->GetTransform()->Rotate(Vector3D::left, 15);
        const auto spiderGameObject = new GameObject(Vector3D(0, 1, 0));
        spiderGameObject->GetTransform()->Rotate(Vector3D::right, 45);
        spiderGameObject->GetTransform()->Rotate(Vector3D::up, 90);
        spiderGameObject->GetTransform()->Scale(Vector3D::one * 0.01f);
        const auto bottleGameObject = new GameObject(Vector3D(1, 0, 0));
        bottleGameObject->GetTransform()->Rotate(Vector3D::up, 180);
        bottleGameObject->GetTransform()->Scale(Vector3D::one * 5.0f);

        const auto sphereRenderComponent = m_SphereGameObject->AddComponent<ModelRenderComponent>();
        Model* sphereModel = new Model("assets/models/Sphere.obj");
        auto& sphereMaterial = sphereModel->GetMaterial(0);
        sphereMaterial->RenderPipeline = &RenderingData::GetPipeline(ShadingModel::GoogleFilament);
        sphereMaterial->MainColor = Color(0.9f, 0.1f, 0.1f, 1.0f);
        // sphereMaterial->SetColor("_SpecularColor", Color::yellow);
        sphereMaterial->SetColor("_EmissiveColor", Color::black);
        sphereMaterial->SetFloat("_Metallic", 0.0f);
        sphereMaterial->SetFloat("_Roughness", 0.15f);
        sphereMaterial->SetFloat("_Reflectance", 1.0f);
        sphereMaterial->SetFloat("_Shininess", 1024.0f);
        Logger::Debug("{} shininess: {}", sphereMaterial->Name, sphereMaterial->GetFloat("_Shininess"));
        sphereRenderComponent->SetModel(sphereModel);

        const auto starRenderComponent = starGameObject->AddComponent<ModelRenderComponent>();
        Model* starModel = new Model("assets/models/Star.obj");
        auto& starMaterial = starModel->GetMaterial(0);
        starMaterial->MainColor = Color(0.8f, 0.65f, 0.0f, 1.0f);
        starMaterial->SetFloat("_Metallic", 0.85f);
        starMaterial->SetFloat("_Roughness", 0.25f);
        starRenderComponent->SetModel(starModel);

        const auto spiderRenderComponent = spiderGameObject->AddComponent<ModelRenderComponent>();
        Model* spiderModel = new Model("assets/models/spider/spider.obj");
        Logger::Debug("Spider Materials: {}", spiderModel->GetMaterials().size());
#if 0
        for (const auto& material: spiderModel->GetMaterials())
        {
            Logger::Trace("Spider material name: {}", material->Name);
            Logger::Trace("Spider material color: (R:{},G:{},B:{},A:{})",
                material->MainColor.r,
                material->MainColor.g,
                material->MainColor.b,
                material->MainColor.a
            );
        }
#endif

        if constexpr (constexpr bool EDIT_SPIDER_COLORS = false)
        {
            const Color spiderBody = Color(0.5f, 0.25f, 0.1f, 1.0f);
            const Color spiderFangs = Color::white;
            const Color spiderEyes = Color::yellow;

            spiderModel->GetMaterial(0)->MainColor = spiderBody;
            spiderModel->GetMaterial(1)->MainColor = spiderBody;
            spiderModel->GetMaterial(2)->MainColor = spiderFangs;
            spiderModel->GetMaterial(3)->MainColor = spiderEyes;
        }
        spiderRenderComponent->SetModel(spiderModel);

        bottleGameObject->AddComponent<ModelRenderComponent>()->SetModel(new Model("assets/models/WaterBottle/WaterBottle.gltf"));

        const auto dirLightGameObject = new GameObject(Vector3D(4.0f, 1.0f, 2.5f));
        const auto dirLightComponent = dirLightGameObject->AddComponent<LightComponent>();

        auto dirLightData = dirLightComponent->GetLightData();
        dirLightData.Intensity = 5.0f;
        dirLightData.Type = LightType::Directional;
        dirLightData.Unit = PhotometricUnit::Lux;
        dirLightComponent->SetLightData(dirLightData);

        dirLightGameObject->GetTransform()->Rotate(Vector3D::up, 45.0f);
        dirLightGameObject->GetTransform()->Rotate(Vector3D::left, 35.264f);

        const auto pointLightGameObject = new GameObject(Vector3D(4.0f, 1.0f, 2.5f));
        const auto pointLightComponent = pointLightGameObject->AddComponent<LightComponent>();

        auto pointLightData = pointLightComponent->GetLightData();
        pointLightData.LightColor = Color::cyan;
        pointLightData.Intensity = 40.0f;
        pointLightData.Type = LightType::Point;
        pointLightData.Unit = PhotometricUnit::Candela;
        pointLightComponent->SetLightData(pointLightData);

        const auto spotLightGameObject = new GameObject(Vector3D(0.0f, 0.0f, 2.5f));
        const auto spotLightComponent = spotLightGameObject->AddComponent<LightComponent>();

        auto spotLightData = spotLightComponent->GetLightData();
        spotLightData.LightColor = Color::yellow;
        spotLightData.Intensity = 40.0f;
        spotLightData.Type = LightType::Spot;
        spotLightData.Unit = PhotometricUnit::Candela;
        spotLightComponent->SetLightData(spotLightData);

        m_Scene->AddGameObject(m_SphereGameObject);
        m_Scene->AddGameObject(starGameObject);
        m_Scene->AddGameObject(spiderGameObject);
        m_Scene->AddGameObject(bottleGameObject);
        m_Scene->AddGameObject(dirLightGameObject);
        m_Scene->AddGameObject(pointLightGameObject);
        m_Scene->AddGameObject(spotLightGameObject);

        m_SceneRenderer = SceneRenderer(m_Scene);
        m_SceneRenderer.SetEditorCamera(m_EditorCamera);

        TextureDescription textureDesc = {};
        auto refArray = RefArray<Texture, 5>();
        const auto ref = refArray.CreateRef(rng.Range(0, 4), textureDesc);
        Logger::Info(ref->GetRendererID());

        auto dynamicRefArray = DynamicRefArray<Texture>(1);
        dynamicRefArray.EmplaceNew(textureDesc);
        auto dynRef1 = dynamicRefArray.CreateRefAt(0);
        dynamicRefArray.EmplaceNew(textureDesc);
        auto dynRef2 = dynamicRefArray.CreateRefAt(0);

        OG_ASSERT(dynRef1.Get() == dynRef2.Get(), "Bad pointer sync");

        TextureDescription renderTargetDesc = {};
        renderTargetDesc.ImageExtent = { 800, 600, 1};
        renderTargetDesc.ImageFormat = ImageFormat::RGBA8;
        renderTargetDesc.SampleCount = SampleCount::Count4;
        renderTargetDesc.GenerateMipmaps = false;

        FramebufferDescription framebufferDesc = {};
        framebufferDesc.RenderTargets[0] = CreateRef<Texture>(renderTargetDesc);
        framebufferDesc.ClearValues[0].Color = Color::black;
        framebufferDesc.Attachments[0] = AttachmentType::Color;
        framebufferDesc.Width = 800;
        framebufferDesc.Height = 600;

        m_Framebuffer = new Framebuffer(framebufferDesc);
    }

    void Update() override {
        if (GetWindow()->ShouldClose())
            Quit();

        m_SphereGameObject->GetTransform()->Rotate(Vector3D::up, 1.0f);
        m_Scene->OnUpdate();

#if ROTATE_CAMERA
        static float angle = 0.0f;
        float speed = 1.5f;
        m_EditorCamera->SetPosition(
            Vector3D(
                0.5f * cos(angle) - 3.0f * sin(angle),
                1.0f,
                3.0f * cos(angle) + 0.5f * sin(angle)
            ));
        angle += speed * float(1.0 / 144.0);
#endif

        m_EditorCamera->SetView(Matrix4x4::LookAt(m_EditorCamera->GetPosition(), Vector3D::zero, Vector3D::up));
    }

    void Render() override {
        RenderSystem::BeginFrame();

        // NOTE: on a proper editor application, we can use two similar scene renderers which only differs on
        // having an additional editor camera
        m_SceneRenderer.BeginRendering(m_Framebuffer);
        RenderSystem::RenderScene(m_SceneRenderer);
        m_SceneRenderer.EndRendering();

        RenderCommand::BeginRenderPass(m_Framebuffer);
        m_TrianglePipeline->Bind();
        RenderCommand::BindVertexArray(m_TriangleVertexArray);
        RenderCommand::SetVertexBuffer(m_VertexBuffer, m_TriangleVertexAttribBinding);
        RenderCommand::SetPrimitiveTopology(PrimitiveTopology::Triangles);
        RenderCommand::Draw(0, 3);
        RenderCommand::EndRenderPass();

        RenderCommand::DefaultFrameBuffer();

        RenderSystem::EndFrame();
        GetWindow()->SwapBuffers();
    }

    void Cleanup() override {
        Logger::Trace("Resource cleanup...");
        delete m_EditorCamera;
        delete m_Scene;

        delete m_TriangleVertexArray;
        delete m_VertexBuffer;

        delete m_TrianglePipeline;
    }

private:
    Buffer* m_VertexBuffer = nullptr;
    VertexArray* m_TriangleVertexArray = nullptr;
    VertexAttribBinding m_TriangleVertexAttribBinding = {};

    Pipeline* m_TrianglePipeline = nullptr;

    EditorCamera* m_EditorCamera = nullptr;
    Scene* m_Scene = nullptr;
    GameObject* m_SphereGameObject = nullptr;

    SceneRenderer m_SceneRenderer = nullptr;

    Framebuffer* m_Framebuffer = nullptr;
};

OpenGraphics::Application* OpenGraphics::CreateApplication() {
    return new SandboxApp();
}
