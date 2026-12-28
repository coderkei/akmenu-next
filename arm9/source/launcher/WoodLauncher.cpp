/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "WoodLauncher.h"

bool WoodLauncher::preflight() {
    printError(lang().GetString("loader", "wood unavailable",
                               "Wood Loader is unavailable. Select another ROM loader."));
    return false;
}

bool WoodLauncher::launchRom(std::string, std::string, u32, u32, u32, bool) {
    return preflight();
}
