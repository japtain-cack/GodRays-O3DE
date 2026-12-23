/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#include <AzTest/AzTest.h>
#include <GodRays/RenderPassOrder.h>

#include <initializer_list>
#include <string>

namespace GodRays
{
    namespace
    {
        auto HasPasses(std::initializer_list<const char*> present)
        {
            return [present](const char* name)
            {
                for (const char* candidate : present)
                {
                    if (std::string(candidate) == name)
                    {
                        return true;
                    }
                }
                return false;
            };
        }

        TEST(RenderPassOrderTests, NamesTheGodRaysPass)
        {
            EXPECT_STREQ(RenderPassSlotName(RenderPassSlot::GodRays), "GodRaysPass");
        }

        TEST(RenderPassOrderTests, InsertsGodRaysBeforeLaterWeatherPasses)
        {
            constexpr RenderPassSlot owned[] = { RenderPassSlot::GodRays };

            RenderPassInsertion result = ResolveRenderPassInsertion(owned, 1, HasPasses({}));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::Transparent);

            result = ResolveRenderPassInsertion(owned, 1, HasPasses({ "PrecipitationPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::PrecipitationFallback);

            result = ResolveRenderPassInsertion(owned, 1, HasPasses({ "FogMachinePass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::FogVolume);

            result = ResolveRenderPassInsertion(
                owned, 1, HasPasses({ "PrecipitationPass", "TornadoPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::PrecipitationFallback);
        }

        TEST(RenderPassOrderTests, InsertsGodRaysAfterCloudsWhenNoLaterPassExists)
        {
            constexpr RenderPassSlot owned[] = { RenderPassSlot::GodRays };

            RenderPassInsertion result = ResolveRenderPassInsertion(
                owned, 1, HasPasses({ "CloudscapeRasterPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::After);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::Clouds);

            result = ResolveRenderPassInsertion(
                owned, 1, HasPasses({ "CelestialCycleNightPass", "CloudscapeRasterPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::After);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::Clouds);

            // A downstream weather pass wins over clouds.
            result = ResolveRenderPassInsertion(
                owned, 1, HasPasses({ "CloudscapeRasterPass", "FogMachinePass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::FogVolume);
        }
    }
} // namespace GodRays
