/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#include "GodRaysFeatureProcessor.h"

#include <GodRays/RenderPassOrder.h>
#include <AzCore/Math/MathUtils.h>
#include <AzCore/Serialization/SerializeContext.h>
#include <Atom/RPI.Public/RenderPipeline.h>
#include <Atom/RPI.Reflect/Pass/PassRequest.h>

namespace GodRays
{
    void GodRaysFeatureProcessor::Reflect(AZ::ReflectContext* context)
    {
        if (auto* serializeContext = azrtti_cast<AZ::SerializeContext*>(context))
        {
            serializeContext
                ->Class<GodRaysFeatureProcessor, FeatureProcessor>()
                ;
        }
    }

    void GodRaysFeatureProcessor::Activate()
    {
        EnableSceneNotification();
    }

    void GodRaysFeatureProcessor::Deactivate()
    {
        DisableSceneNotification();
        for (auto& pass : m_passes)
        {
            pass->QueueForRemoval();
        }
        m_passes.clear();
        AZStd::lock_guard<AZStd::mutex> lock(m_stateMutex);
        m_slots.clear();
    }

    void GodRaysFeatureProcessor::Simulate([[maybe_unused]] const FeatureProcessor::SimulatePacket& packet)
    {

    }

    void GodRaysFeatureProcessor::AddRenderPasses(AZ::RPI::RenderPipeline* pipeline)
    {
        if (!pipeline ||
            pipeline->FindFirstPass(AZ::Name("GodRaysPass")) ||
            !pipeline->FindFirstPass(AZ::Name("DepthPrePass")) ||
            !pipeline->FindFirstPass(AZ::Name("OpaquePass")) ||
            !pipeline->FindFirstPass(AZ::Name("TransparentPass")))
        {
            return;
        }
        AZ::RPI::PassRequest request;
        request.m_passName = AZ::Name("GodRaysPass");
        request.m_templateName = AZ::Name("GodRaysPassTemplate");
        request.m_connections = {
            { AZ::Name("Depth"), { AZ::Name("DepthPrePass"), AZ::Name("Depth") } },
            { AZ::Name("Color"), { AZ::Name("OpaquePass"), AZ::Name("Output") } }
        };
        auto pass = AZ::RPI::PassSystemInterface::Get()->CreatePassFromRequest(&request);
        if (!pass)
        {
            return;
        }
        // Night sky, then clouds, then god rays, then weather/hazards, then
        // transparent geometry (shared RenderPassOrder convention).
        constexpr RenderPassSlot ownedSlots[] = { RenderPassSlot::GodRays };
        const RenderPassInsertion insertion = ResolveRenderPassInsertion(
            ownedSlots, AZ_ARRAY_SIZE(ownedSlots),
            [pipeline](const char* name) { return pipeline->FindFirstPass(AZ::Name(name)) != nullptr; });
        const AZ::Name anchorName(RenderPassSlotName(insertion.m_anchor));
        const bool inserted = insertion.m_mode == RenderPassInsertion::Mode::Before
            ? pipeline->AddPassBefore(pass, anchorName)
            : pipeline->AddPassAfter(pass, anchorName);
        if (inserted)
        {
            // Release passes from a previous rebuild of this pipeline.
            AZStd::erase_if(m_passes, [pipeline](const auto& oldPass)
            {
                return !oldPass->GetRenderPipeline() || oldPass->GetRenderPipeline() == pipeline;
            });
            m_passes.push_back(pass);
            AZ_Printf("GodRays", "Installed screen-space GodRaysPass (depth only).\n");
        }
    }

    void GodRaysFeatureProcessor::OnRenderPipelineChanged(AZ::RPI::RenderPipeline* pipeline, RenderPipelineChangeType changeType)
    {
        if (changeType == RenderPipelineChangeType::Removed)
        {
            AZStd::erase_if(m_passes, [pipeline](const auto& pass)
            {
                return !pass->GetRenderPipeline() || pass->GetRenderPipeline() == pipeline;
            });
        }
    }

    GodRaysHandle GodRaysFeatureProcessor::AcquireGodRays()
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_stateMutex);
        if (m_nextHandle == InvalidGodRaysHandle)
        {
            m_nextHandle = 1;
        }
        GodRaysSlot slot;
        slot.m_handle = m_nextHandle++;
        m_slots.push_back(slot);
        return slot.m_handle;
    }

    void GodRaysFeatureProcessor::ReleaseGodRays(GodRaysHandle& handle)
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_stateMutex);
        AZStd::erase_if(m_slots, [handle](const GodRaysSlot& slot)
        {
            return slot.m_handle == handle;
        });
        handle = InvalidGodRaysHandle;
    }

    void GodRaysFeatureProcessor::UpdateGodRays(GodRaysHandle handle, const GodRaysData& data)
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_stateMutex);
        for (GodRaysSlot& slot : m_slots)
        {
            if (slot.m_handle == handle)
            {
                slot.m_data = data;
                return;
            }
        }
    }

    bool GodRaysFeatureProcessor::GetActiveGodRays(GodRaysData& outData) const
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_stateMutex);
        const GodRaysSlot* best = nullptr;
        float bestWeight = 0.0f;
        for (const GodRaysSlot& slot : m_slots)
        {
            const GodRaysComponentConfig& cfg = slot.m_data.m_configuration;
            if (!cfg.m_enabled || cfg.m_intensity <= 0.0f || cfg.m_maxBrightness <= 0.0f)
            {
                continue;
            }
            const float strength = AZ::GetClamp(slot.m_data.m_sourceStrength, 0.0f, 1.0f);
            if (strength <= 0.0001f)
            {
                continue;
            }
            const float weight = strength * cfg.m_intensity;
            if (weight > bestWeight)
            {
                best = &slot;
                bestWeight = weight;
            }
        }
        if (!best)
        {
            return false;
        }
        outData = best->m_data;
        return true;
    }
}
