/*
    romlauncher.h
    Copyright (C) 2010 yellow wood goblin

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include "dsrom.h"

enum TLaunchResult {
    ELaunchRomOk,
    ELaunchSDOnly,
    ELaunchRestoreFail,
    ELaunchSlowSD,
    ELaunchNoFreeSpace,
    ELaunchLoaderUnavailable
};

TLaunchResult launchRom(const std::string& aFullPath, DSRomInfo& aRomInfo, bool aMenu,
                        const std::string& favorite, const std::string& shortcut = {});
void launchArgvShortcut(const std::string& shortcut, const std::string& favorite);
void autoLaunchRom(const std::string& aFullPath, const std::string& favorite);
