/*
    romlauncher.cpp
    Copyright (C) 2010 yellow wood goblin
    Copyright (C) 2026 coderkei

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include <sys/stat.h>
#include <strings.h>
#include "romlauncher.h"
#include "cheat.h"
#include "exptools.h"
#include "flags.h"
#include "language.h"
#include "recent.h"
#include "thememusic.h"

#include "launcher/ArgvShortcut.h"
#include "launcher/HomebrewLauncher.h"
#include "launcher/ILauncher.h"
#include "launcher/NdsBootstrapLauncher.h"
#include "launcher/DSpicoLauncher.h"
#include "launcher/WoodLauncher.h"
#include "launcher/RetailLoader.h"
#include "fsmngr.h"
#include "launcher/nds_loader_arm9.h"

static SAVE_TYPE PrefillGame(u32 aGameCode) {
    if (0x45444759 == aGameCode)  // YGDE: 2209 - Diary Girl (USA)
    {
        // usa game dont have 16M save
        return ST_UNKNOWN;
    }
    switch (aGameCode & 0xffffff) {
        case 0x385959:  // YY8*: 2436 - Kakushi E Mystery - Riku to Yohan - Kieta 2-mai no E (Japan)
            return ST_64K;
        case 0x533243:  // C2S*: Pokemon Mystery Dungeon - Explorers of Sky
            return ST_1M;
        case 0x593241:  // A2Y*: Ganbaru Watashi no Kakei Diary
        case 0x4c5a41:  // AZL*: Nintendo Presents - Style Boutique
        case 0x494b42:  // BKI*: Legend of Zelda, The - Spirit Tracks
        case 0x503643:  // C6P*: Picross 3D
        case 0x574d49:  // IMW*: Walk with Me!
        case 0x4e4259:  // YBN*: 100 Classic Book Collection
        case 0x544556:  // VET*: 1000 Cooking Recipes from Elle a Table
            return ST_8M;
        case 0x444759:  // YGD*: Winx Club - Secret Diary 2009
        case 0x565042:  // BPV*: Puzzler World
            return ST_16M;
        case 0x425841:  // AXB*: Daigassou! Band-Brothers DX
        case 0x414156:  // VAA*: Eigokoro Kyoushitsu DS
            return ST_64M;
    }
    return ST_UNKNOWN;
}

static u32 SaveMask(SAVE_TYPE st) {
    u32 result;
    switch (st) {
        case ST_NOSAVE:
            result = PATCH_SAVE_NO;
            break;
        case ST_4K:
            result = 0;
            break;
        case ST_64K:
            result = 4;
            break;
        case ST_512K:
            result = 7;
            break;
        case ST_1M:
            result = 8;
            break;
        case ST_2M:
            result = 9;
            break;
        case ST_4M:
            result = 10;
            break;
        case ST_8M:
            result = 11;
            break;
        case ST_16M:
            result = 12;
            break;
        case ST_32M:
            result = 13;
            break;
        case ST_64M:
            result = 14;
            break;
        default:
            result = 10;  // 4M default
            break;
    }
    return result;
}

static u32 SaveSize(SAVE_TYPE st) {
    u32 result;
    switch (st) {
        case ST_NOSAVE:
            result = 0;
            break;
        case ST_4K:
            result = 512;
            break;
        case ST_64K:
            result = 8192;
            break;
        case ST_512K:
            result = 65536;
            break;
        case ST_1M:
            result = 131072;
            break;
        case ST_2M:
            result = 262144;
            break;
        case ST_4M:
            result = 524288;
            break;
        case ST_8M:
            result = 1048576;
            break;
        case ST_16M:
            result = 2097152;
            break;
        case ST_32M:
            result = 4194304;
            break;
        case ST_64M:
            result = 8388608;
            break;
        default:
            result = 524288;  // 4M default
            break;
    };
    return result;
}

TLaunchResult launchRom(const std::string& aFullPath, DSRomInfo& aRomInfo, bool aMenu,
                        const std::string& favorite, const std::string& shortcut) {
    u32 flags = 0;
    long cheatOffset = 0;
    size_t cheatSize = 0;
    std::string saveName;
    ILauncher* launcher = nullptr;
    const bool isDsiWare = aRomInfo.isDSiWare();
    const bool isHomebrew = aRomInfo.isHomebrew() && !isDsiWare;
    bool hb = false;

    if (!isHomebrew) {
        const bool dsiMode = isDSiMode();
        const bool woodEligible = canUseWoodLoader(fsManager().isFlashcart(), dsiMode,
                aFullPath.compare(0, 5, "fat:/") == 0, isDsiWare, aRomInfo.isNdz());
        const RetailLoader selectedLoader = selectRetailLoader(aRomInfo.saveInfo().getLoader(),
                gs().pico, gs().woodLoader, woodEligible, !aFullPath.empty() && aFullPath[0] == 's',
                isDsiWare, dsiMode, aRomInfo.isNdz());
        if (selectedLoader == RetailWood && !WoodLauncher::preflight())
            return ELaunchLoaderUnavailable;

        u32 gameCode;
        memcpy(&gameCode, aRomInfo.saveInfo().gameCode, sizeof(gameCode));  // because alignment
        bool isBigSave = false;
        u32 bigSaveSize = 8 * 1024 * 1024;
        u32 bigSaveMask = 14;
        // reading speed setting
        std::string disk = aFullPath.substr(0, 5);
        // bool dma = false, protection = aRomInfo.saveInfo().isProtection();
        bool protection = aRomInfo.saveInfo().isProtection();
        u32 speed = 0;
        {
            if (protection) speed = 0x1fff;
            // dma = aRomInfo.saveInfo().isDMA();
            aRomInfo.saveInfo().isDMA();
            flags |= PATCH_DMA;
            if ((gameCode & 0xffffff) ==
                0x425855)  // 4950 - Jam with the Band (Europe) (En,Fr,De,Es,It)
            {
                isBigSave = true;
                bigSaveSize = 32 * 1024 * 1024;
                bigSaveMask = 0;
            }
            if ((gameCode & 0xffffff) ==
                0x524f55)  // 3690 - Made in Ore (Japan) & 4812 - WarioWare D.I.Y. (USA)
            {
                isBigSave = true;
                bigSaveSize = 32 * 1024 * 1024;
                bigSaveMask = 0;
            }
        }

        const std::string saveLocation = cSaveManager::saveLocation(aFullPath);
        if (gs().saveDir) {
            const std::string directory = saveLocation.substr(0, saveLocation.find_last_of("/\\"));
            if (access(directory.c_str(), F_OK) != 0) {
                mkdir(directory.c_str(), 0777);
            }
        }

        const u8 saveSlot = gs().saveSlotOverride >= 0
                                    ? gs().saveSlotOverride
                                    : aRomInfo.saveInfo().getSlot();
        saveName = cSaveManager::generateSaveName(saveLocation, saveSlot);

        // If DSiWare, don't make a .sav. Well, you could but it's not gonna get used.
        if (!isDsiWare && isBigSave) {
            isBigSave = cSaveManager::initializeSaveFile(saveLocation, saveSlot,
                                                         bigSaveSize);
            if (!isBigSave) return ELaunchNoFreeSpace;
            flags |= PATCH_SD_SAVE | (bigSaveMask << PATCH_SAVE_SHIFT);
        } else if (!isDsiWare) {
            SAVE_TYPE st = (SAVE_TYPE)aRomInfo.saveInfo().saveType;
            if (ST_UNKNOWN == st) st = ST_AUTO;
            SAVE_TYPE st_new = PrefillGame(gameCode);
            if (st_new != ST_UNKNOWN)  // special save size
            {
                if (st_new != st) {
                    st = st_new;
                    aRomInfo.saveInfo().saveType = st;
                    saveManager().updateCustomSaveList(aRomInfo.saveInfo());
                }
            }
            if (cSaveManager::initializeSaveFile(saveLocation, saveSlot, SaveSize(st))) {
                flags |= PATCH_SD_SAVE | (SaveMask(st) << PATCH_SAVE_SHIFT);
            } else {
                return ELaunchNoFreeSpace;
            }
        }
        __NDSHeader->cardControl13 = 0x00406000 | speed;

        if (aRomInfo.saveInfo().isDownloadPlay()) flags |= PATCH_DOWNLOAD_PLAY;
        if (aRomInfo.saveInfo().isCheat()) {
            u32 gameCode, crc32;

            if (cCheat::romData(aFullPath, gameCode, crc32)) {
                FILE* dat = fopen((SFN_CHEATS).c_str(), "rb");
                if (dat) {
                    if (cCheat::searchCheatData(dat, gameCode, crc32, cheatOffset, cheatSize)) {
                        flags |= PATCH_CHEATS;
                    }
                    fclose(dat);
                }
            }
        }
        if (aRomInfo.saveInfo().isSoftReset()) flags |= PATCH_SOFT_RESET;
        if (aRomInfo.saveInfo().isLinkage()) flags |= PATCH_LINKAGE;
        u8 language = aRomInfo.saveInfo().getLanguage();
        if (language) flags |= (language << PATCH_LANGUAGE_SHIFT) & PATCH_LANGUAGE_MASK;

        switch (selectedLoader) {
            case RetailWood:
                launcher = new WoodLauncher();
                break;
            case RetailPico:
                launcher = new DSpicoLauncher();
                break;
            default:
                launcher = new NdsBootstrapLauncher();
                break;
        }

    } else {
        switch (gs().hbStrap) {
            case 1:
                hb = true;
                launcher = new NdsBootstrapLauncher();
                break;
            case 2:
                hb = true;
                launcher = new DSpicoLauncher();
                break;
            default:
                launcher = new HomebrewLauncher();
                break;
        }
    }
    // Keep title settings and saves tied to the executable, but replay the shortcut.
    const auto& historyPath = shortcut.empty() ? aFullPath : shortcut;
    const bool savedLast = (!isHomebrew || !aMenu) && (!isDsiWare || !shortcut.empty()) &&
                           saveManager().saveLastInfo(historyPath, favorite);
    if (!isHomebrew || !shortcut.empty()) {
        cRecent::AddToRecent(historyPath);
    }
    themeMusic().stop();
    if (!launcher->launchRom(aFullPath, saveName, flags, cheatOffset, cheatSize, hb)) {
        if (!shortcut.empty() && savedLast) saveManager().clearLastInfo();
        themeMusic().start();
    }
    return ELaunchRomOk;
}

void launchArgvShortcut(const std::string& shortcut, const std::string& favorite) {
    std::vector<std::string> arguments;
    switch (readArgvShortcut(shortcut, arguments)) {
        case ArgvShortcutError::ReadFailed:
            printError(lang().GetString("loader", "argv read failed", "Could not read the shortcut."));
            return;
        case ArgvShortcutError::TooLarge:
            printError(lang().GetString("loader", "argv too large", "Shortcut exceeds the 4 KiB limit."));
            return;
        case ArgvShortcutError::InvalidArguments:
            printError(lang().GetString("loader", "argv invalid",
                                        "Check the shortcut's quoting and 16-argument limit."));
            return;
        case ArgvShortcutError::InvalidTarget:
            printError(lang().GetString("loader", "argv invalid target",
                                        "The shortcut must point to a DS or DSi executable."));
            return;
        case ArgvShortcutError::None:
            break;
    }

    const std::string& target = arguments.front();
    struct stat st;
    if (stat(target.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {
        printLoaderNotFound(target, lang().GetString("loader", "argv target missing",
                                                    "Check the executable path in the shortcut:"));
        return;
    }
    DSRomInfo rominfo;
    rominfo.MayBeDSRom(target);
    if (!rominfo.isDSRom()) {
        printError(lang().GetString("loader", "argv bad executable",
                                    "Could not read a valid DS or DSi title at the shortcut path."));
        return;
    }
    const bool homebrew = rominfo.isHomebrew() && !rominfo.isDSiWare();
    const bool isMenu = homebrew &&
                        !strcasecmp(target.c_str() + target.find_last_of('/') + 1, "BOOT.NDS");
    if (arguments.size() == 1) {
        if (launchRom(target, rominfo, isMenu, favorite, shortcut) == ELaunchNoFreeSpace)
            printSavePreparationError();
        return;
    }
    if (!homebrew) {
        printError(lang().GetString("loader", "argv retail arguments",
                                    "Only homebrew shortcuts can pass extra arguments."));
        return;
    }

    // Use the loader that can pass the entire argument list unchanged.
    std::vector<const char*> argv;
    argv.reserve(arguments.size());
    for (const auto& argument : arguments) argv.push_back(argument.c_str());
    const bool savedLast = !isMenu && saveManager().saveLastInfo(shortcut, favorite);
    cRecent::AddToRecent(shortcut);
    themeMusic().stop();
    if (!checkNdsLaunch(runNdsFile(argv.front(), argv.size(), argv.data()))) {
        if (savedLast) saveManager().clearLastInfo();
        themeMusic().start();
    }
}

void autoLaunchRom(const std::string& aFullPath, const std::string& favorite) {
    if (isArgvShortcut(aFullPath)) {
        launchArgvShortcut(aFullPath, favorite);
        return;
    }
    DSRomInfo rominfo;
    rominfo.MayBeDSRom(aFullPath);
    if (rominfo.isDSRom() && launchRom(aFullPath, rominfo, false, favorite) == ELaunchNoFreeSpace) {
        printSavePreparationError();
    }
}
