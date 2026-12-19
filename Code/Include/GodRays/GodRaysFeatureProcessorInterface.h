/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#pragma once

#include <AzCore/base.h>
#include <Atom/RPI.Public/FeatureProcessor.h>
#include <GodRays/GodRaysComponentConfig.h>

namespace GodRays
{
    struct GodRaysData
    {
        GodRaysComponentConfig m_configuration;
        AZ::Vector3 m_direction = AZ::Vector3::CreateAxisY();
        //! Continuous source light response sampled on the simulation/main thread
        //! from the owning Directional Light (0 = dark/off, 1 = full reference output).
        float m_sourceStrength = 0.0f;
        // The Directional Light entity this instance was acquired from.
        AZ::EntityId m_entityId;
    };
    using GodRaysHandle = AZ::u32;
    inline constexpr GodRaysHandle InvalidGodRaysHandle = 0;

    // GodRaysFeatureProcessorInterface provides an interface to the feature processor for code outside of Atom
    class GodRaysFeatureProcessorInterface
        : public AZ::RPI::FeatureProcessor
    {
    public:
        AZ_RTTI(GodRaysFeatureProcessorInterface, "{F64F5612-0754-49B3-9A65-467F19BB592E}", AZ::RPI::FeatureProcessor);
        virtual GodRaysHandle AcquireGodRays() = 0;
        virtual void ReleaseGodRays(GodRaysHandle& handle) = 0;
        //! Update a component's source/config snapshot from the main/simulation thread.
        virtual void UpdateGodRays(GodRaysHandle handle, const GodRaysData& data) = 0;
        //! Render-pass query: copies the active source snapshot (highest weighted
        //! enabled source) under the feature processor's state lock.
        virtual bool GetActiveGodRays(GodRaysData& outData) const = 0;
    };
}
