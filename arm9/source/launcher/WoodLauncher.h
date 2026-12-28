/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

#include "ILauncher.h"

class WoodLauncher : public ILauncher {
  public:
    static bool preflight();
    bool launchRom(std::string romPath, std::string savePath, u32 flags,
                   u32 cheatOffset, u32 cheatSize, bool hb) override;
};
