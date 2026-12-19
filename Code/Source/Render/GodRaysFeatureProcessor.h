/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#pragma once

#include <GodRays/GodRaysFeatureProcessorInterface.h>
#include <Atom/RPI.Public/Pass/Pass.h>
#include <AzCore/std/containers/vector.h>
#include <AzCore/std/parallel/mutex.h>

namespace GodRays
{
    class GodRaysFeatureProcessor final
        : public GodRaysFeatureProcessorInterface
    {
    public:
        AZ_RTTI(GodRaysFeatureProcessor, "{0FD6C12C-0D2C-4C47-A7F4-658102887E73}", GodRaysFeatureProcessorInterface);
        AZ_CLASS_ALLOCATOR(GodRaysFeatureProcessor, AZ::SystemAllocator)

        static void Reflect(AZ::ReflectContext* context);

        GodRaysFeatureProcessor() = default;
        virtual ~GodRaysFeatureProcessor() = default;

        // FeatureProcessor overrides
        void Activate() override;
        void Deactivate() override;
        void Simulate(const FeatureProcessor::SimulatePacket& packet) override;
        GodRaysHandle AcquireGodRays() override;
        void ReleaseGodRays(GodRaysHandle& handle) override;
        void UpdateGodRays(GodRaysHandle handle, const GodRaysData& data) override;
        bool GetActiveGodRays(GodRaysData& outData) const override;
        void AddRenderPasses(AZ::RPI::RenderPipeline* pipeline) override;
        void OnRenderPipelineChanged(AZ::RPI::RenderPipeline* pipeline, AZ::RPI::SceneNotification::RenderPipelineChangeType changeType) override;

    private:
        struct GodRaysSlot
        {
            GodRaysHandle m_handle = InvalidGodRaysHandle;
            GodRaysData m_data;
        };

        AZStd::vector<AZ::RPI::Ptr<AZ::RPI::Pass>> m_passes;
        mutable AZStd::mutex m_stateMutex;
        AZStd::vector<GodRaysSlot> m_slots;
        GodRaysHandle m_nextHandle = 1;
    };
}
