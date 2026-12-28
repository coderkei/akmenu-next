/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

#include <cstdint>

// Per-game loader IDs.
enum RetailLoader : uint8_t {
    RetailPico = 0,
    RetailBootstrap = 1,
    RetailGlobal = 2,
    RetailWood = 3
};

constexpr bool canUseWoodLoader(bool flashcart, bool dsiMode, bool flashcartPath,
                                bool dsiWare, bool ndZ) {
    return flashcart && !dsiMode && flashcartPath && !dsiWare && !ndZ;
}

// Use the existing Pico/bootstrap preference if Wood cannot be used.
constexpr RetailLoader selectRetailLoader(uint8_t overrideLoader, bool globalPico,
                                          bool globalWood, bool woodEligible,
                                          bool sdPath, bool dsiWare, bool dsiMode,
                                          bool ndZ) {
    if (ndZ) return RetailPico;
    if (woodEligible && (overrideLoader == RetailWood ||
                         (overrideLoader == RetailGlobal && globalWood)))
        return RetailWood;

    const bool useGlobal = overrideLoader == RetailGlobal || overrideLoader == RetailWood;
    const bool usePico = ((useGlobal && globalPico) || overrideLoader == RetailPico) &&
                         !sdPath && (!dsiWare || dsiMode);
    return usePico ? RetailPico : RetailBootstrap;
}
