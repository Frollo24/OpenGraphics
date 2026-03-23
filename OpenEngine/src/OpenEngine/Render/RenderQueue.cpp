#include "ogpch.h"
#include "RenderQueue.h"

#include "OpenEngine/Elements/Material.h"
#include "OpenEngine/Elements/Model.h"
#include "OpenEngine/Render/Pipeline.h"
#include "OpenEngine/Scene/Transform.h"

namespace OpenGraphics
{
    void RenderQueue::Submit(const RenderSubmission& submission)
    {
        m_Submissions.push_back(submission);
    }

    void RenderQueue::Sort()
    {
        std::unordered_map<const void*, uint64_t> firstAppearance;
        for (RenderSubmission& submission : m_Submissions)
        {
            size_t appearanceCount = firstAppearance.size();
            const auto pipelineOrderIt = firstAppearance.try_emplace(submission.ObjectPipeline, appearanceCount).first;
            const uint64_t pipelineOrder = pipelineOrderIt->second;

            appearanceCount = firstAppearance.size();
            const auto materialOrderIt = firstAppearance.try_emplace(submission.ObjectMaterial, appearanceCount).first;
            const uint64_t materialOrder = materialOrderIt->second;

            submission.SortKey = pipelineOrder << 32 | materialOrder;
        }

        // Pipeline -> Material -> Object: the meshes which share a pipeline go together and, among them, the ones
        // which share a material. Those which share both keep the order in which they were submitted
        std::ranges::stable_sort(m_Submissions, {}, &RenderSubmission::SortKey);
    }

    void RenderQueue::Clear()
    {
        m_Submissions.clear();
    }
}
