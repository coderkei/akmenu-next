/*
    Copyright (C) 2024 lifehackerhansol

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <nds/ndstypes.h>

#include "../dsrom.h"
#include "ILauncher.h"

class NdsBootstrapLauncher : public ILauncher {
  public:
    explicit NdsBootstrapLauncher(bool forceDs = false) : _forceDs(forceDs) {}
    static bool confirmRunMode(const std::string& path, SAVE_INFO_EX& settings, bool& forceDs);
    bool launchRom(std::string romPath, std::string savePath, u32 flags, u32 cheatOffset,
                   u32 cheatSize, bool hb) override;
    bool launchPlugin(std::string romPath, const std::string& argumentPath, bool useArgv,
                      bool useHbArgv);

  private:
    bool prepareCheats(void);
    bool prepareIni(bool hb, const std::string& homebrewArg = "",
                    bool homebrewLaunch = false);
    bool launchRomInternal(std::string romPath, std::string savePath, u32 flags,
                           u32 cheatOffset, u32 cheatSize, bool hb,
                           const std::string& homebrewArg);
    bool is3DS(void);
    bool _forceDs;
    bool hotkeyCheck;
    std::string mRomPath;
    std::string mSavePath;
    std::string mBootstrapRoot;
    std::string mDsiWarePubPath;
    std::string mDsiWarePrvPath;
    std::string mBannerSavePath;
    u32 mFlags;
    DSRomInfo _romInfo;
};
