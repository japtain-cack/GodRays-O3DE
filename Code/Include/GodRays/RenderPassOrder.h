// SPDX-License-Identifier: Apache-2.0 OR MIT
#pragma once

#include <AzCore/base.h>

namespace GodRays
{
    //! Canonical order of weather/sky/hazard render passes before transparent
    //! geometry. Gems install their passes relative to this shared convention
    //! instead of assuming feature-processor registration order.
    enum class RenderPassSlot : AZ::u8
    {
        SurfaceWeather = 0,
        CelestialNight,
        Clouds,
        GodRays,
        PrecipitationFallback,
        PrecipitationWorld,
        PrecipitationSplash,
        Tornado,
        HeatWaveVolume,
        HeatWaveParticle,
        HeatWaveDistortion,
        FogFallback,
        FogVolume,
        Transparent,
        Count
    };

    inline const char* RenderPassSlotName(RenderPassSlot slot)
    {
        switch (slot)
        {
        case RenderPassSlot::SurfaceWeather: return "SurfaceWeatherLowPass";
        case RenderPassSlot::CelestialNight: return "CelestialCycleNightPass";
        case RenderPassSlot::Clouds: return "CloudscapeRasterPass";
        case RenderPassSlot::GodRays: return "GodRaysPass";
        case RenderPassSlot::PrecipitationFallback: return "PrecipitationPass";
        case RenderPassSlot::PrecipitationWorld: return "PrecipitationWorldPass";
        case RenderPassSlot::PrecipitationSplash: return "PrecipitationSplashPass";
        case RenderPassSlot::Tornado: return "TornadoPass";
        case RenderPassSlot::HeatWaveVolume: return "HeatWaveVolumePass";
        case RenderPassSlot::HeatWaveParticle: return "HeatWaveParticlePass";
        case RenderPassSlot::HeatWaveDistortion: return "HeatWaveDistortion";
        case RenderPassSlot::FogFallback: return "FogMachineFallbackPass";
        case RenderPassSlot::FogVolume: return "FogMachinePass";
        case RenderPassSlot::Transparent: return "TransparentPass";
        default: return nullptr;
        }
    }

    struct RenderPassInsertion
    {
        enum class Mode : AZ::u8
        {
            Before,
            After,
        };

        Mode m_mode = Mode::Before;
        RenderPassSlot m_anchor = RenderPassSlot::Transparent;
    };

    //! Resolves where a pass group should be inserted given the slots it owns
    //! and which canonical passes already exist in the pipeline. Prefers the
    //! nearest downstream pass (insert before it), then the nearest upstream
    //! pass (insert after it), falling back to TransparentPass.
    template<typename HasPassFn>
    inline RenderPassInsertion ResolveRenderPassInsertion(
        const RenderPassSlot* ownedSlots,
        AZ::u8 ownedSlotCount,
        HasPassFn&& hasPass)
    {
        AZ::s8 first = static_cast<AZ::s8>(RenderPassSlot::Count);
        AZ::s8 last = -1;
        for (AZ::u8 index = 0; index < ownedSlotCount && ownedSlots; ++index)
        {
            const AZ::s8 slot = static_cast<AZ::s8>(ownedSlots[index]);
            if (slot < 0 || slot >= static_cast<AZ::s8>(RenderPassSlot::Count)
                || ownedSlots[index] == RenderPassSlot::Transparent)
            {
                continue;
            }
            first = first < slot ? first : slot;
            last = last > slot ? last : slot;
        }
        if (last < 0)
        {
            return { RenderPassInsertion::Mode::Before, RenderPassSlot::Transparent };
        }

        const AZ::s8 transparent = static_cast<AZ::s8>(RenderPassSlot::Transparent);
        // TransparentPass is the fallback anchor, not a downstream neighbor;
        // prefer a real downstream/upstream pass so unknown passes do not drift.
        for (AZ::s8 slot = last + 1; slot < transparent; ++slot)
        {
            const RenderPassSlot candidate = static_cast<RenderPassSlot>(slot);
            const char* name = RenderPassSlotName(candidate);
            if (name && hasPass(name))
            {
                return { RenderPassInsertion::Mode::Before, candidate };
            }
        }
        for (AZ::s8 slot = first - 1; slot >= 0; --slot)
        {
            const RenderPassSlot candidate = static_cast<RenderPassSlot>(slot);
            const char* name = RenderPassSlotName(candidate);
            if (name && hasPass(name))
            {
                return { RenderPassInsertion::Mode::After, candidate };
            }
        }
        return { RenderPassInsertion::Mode::Before, RenderPassSlot::Transparent };
    }
} // namespace GodRays
