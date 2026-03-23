#pragma once

#include "OpenEngine/Core/Base.h"

namespace OpenGraphics
{
    class Mesh;
    class Pipeline;
    class Transform;
    struct Material;

    struct RenderSubmission
    {
        const Pipeline* ObjectPipeline;
        const Material* ObjectMaterial;
        const Transform* ObjectTransform;
        const Mesh* ObjectMesh;
        uint64_t SortKey = 0; // Upper half: Pipeline. Lower half: Material
    };

    class OPEN_API RenderQueue
    {
    public:
        void Submit(const RenderSubmission& submission);
        void Sort();
        void Clear();

        [[nodiscard]] inline const std::vector<RenderSubmission>& GetSubmissions() const { return m_Submissions; }

    private:
        std::vector<RenderSubmission> m_Submissions;
    };
}