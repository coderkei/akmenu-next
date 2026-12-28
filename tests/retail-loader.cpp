/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cassert>
#include "savemngr.h"
#include "launcher/RetailLoader.h"

static_assert(sizeof(SAVE_INFO_EX) == 32, "Existing save record size must not change");
static_assert(RetailPico == 0 && RetailBootstrap == 1 && RetailGlobal == 2 && RetailWood == 3);

static void testFlags() {
    SAVE_INFO_EX info{};
    info.defaults();
    assert(info.getLoader() == RetailGlobal);
    for (uint8_t loader = RetailPico; loader <= RetailWood; ++loader) {
        info.setFlags(0, 2, 2, 2, 0, 2, 0, 0, 0, 2, 0, loader, 2);
        assert(info.getLoader() == loader);
        assert(info.getFlag(SAVE_INFO_EX_LOADER, SAVE_INFO_EX_GLOBAL_LOADER, true) ==
               (loader == RetailWood ? static_cast<uint8_t>(RetailGlobal) : loader));
        assert(bool(info.flags2 & SAVE_INFO_EX_WOOD_LOADER) == (loader == RetailWood));
    }
    info.defaults();
    assert(info.getLoader() == RetailGlobal);
    assert(!(info.flags2 & SAVE_INFO_EX_WOOD_LOADER));
}

static void testRouting() {
    // Compare every legacy preference against the historical selection expression.
    for (uint8_t loader = RetailPico; loader <= RetailGlobal; ++loader)
        for (int pico = 0; pico < 2; ++pico)
            for (int sd = 0; sd < 2; ++sd)
                for (int dsiWare = 0; dsiWare < 2; ++dsiWare)
                    for (int dsiMode = 0; dsiMode < 2; ++dsiMode)
                        for (int ndz = 0; ndz < 2; ++ndz) {
                            bool legacyPico = ndz || (((pico && loader == 2) || loader == 0) &&
                                                      !sd && (!dsiWare || dsiMode));
                            bool eligible = canUseWoodLoader(true, dsiMode, !sd, dsiWare, ndz);
                            assert(selectRetailLoader(loader, pico, false, eligible, sd,
                                       dsiWare, dsiMode, ndz) ==
                                   (legacyPico ? RetailPico : RetailBootstrap));
                        }
    assert(canUseWoodLoader(true, false, true, false, false));
    assert(!canUseWoodLoader(false, false, true, false, false));
    assert(!canUseWoodLoader(true, true, true, false, false));
    assert(!canUseWoodLoader(true, false, false, false, false));
    assert(!canUseWoodLoader(true, false, true, true, false));
    assert(!canUseWoodLoader(true, false, true, false, true));
    assert(selectRetailLoader(RetailGlobal, false, true, true, false, false, false, false) == RetailWood);
    assert(selectRetailLoader(RetailWood, false, false, true, false, false, false, false) == RetailWood);
    assert(selectRetailLoader(RetailPico, false, true, true, false, false, false, false) == RetailPico);
    assert(selectRetailLoader(RetailBootstrap, true, true, true, false, false, false, false) == RetailBootstrap);
    assert(selectRetailLoader(RetailGlobal, true, true, false, true, false, true, false) == RetailBootstrap);
    assert(selectRetailLoader(RetailWood, false, false, false, true, false, true, false) == RetailBootstrap);
    assert(selectRetailLoader(RetailWood, true, true, false, false, false, false, true) == RetailPico);
}

int main() {
    testFlags();
    testRouting();
}
