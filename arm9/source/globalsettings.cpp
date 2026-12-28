/*
    globalsettings.cpp
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2007-2009 somebody
    Copyright (C) 2009 yellow wood goblin

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "globalsettings.h"
#include <string.h>
#include <sys/stat.h>
#include "fontfactory.h"
#include "inifile.h"
#include "overlaylanguage.h"
#include "systemfilenames.h"

cGlobalSettings::cGlobalSettings() {
    fontHeight = 12;
    brightness = 1;
    language = 1;
    langDirectory = "English";
    uiName = "blue skies";
    startupFolder = "...";
    fileListType = 0;
    romTrim = 0;
    showHiddenFiles = false;
    enterLastDirWhenBoot = true;
    scrollSpeed = EScrollFast;
    showGbaRoms = true;
    viewMode = EViewInternal;
    gbaSleepHack = false;
    gbaAutoSave = false;
    saveSlotOverride = -1;
    Animation = true;
    cheats = false;
    softreset = true;
    dma = true;
    sdsave = true;
    cheatDB = false;
    slot2mode = ESlot2Ask;
    saveExt = true;
    saveDir = false;
    dsOnly = false;
    boostCpu = false;
    ignoreCrc16 = false;
    nightly = false;
    safeMode = false;
    debug = false;
    show12hrClock = false;
    showCovers = true;
    playThemeMusic = true;
    autorunWithLastRom = false;
    homebrewreset = false;
    resetHotKey = 0;
    phatCol = false;
    languageOverride = 0;
    hbStrap = 0;
    overridePluginDefaults = false;
    pico = 0;
    woodLoader = false;
    dsiWareUnlaunch = false;
    // Keep legacy icon=1 configurations on the current global icon behavior.
    // Fresh configurations default to theme icons and fall back per asset.
    iconSource = EIconTheme;
    cardReadDma = 0;
    fileSortMode = ESortName;
}

void cGlobalSettings::loadSettings() {
    std::string temp;
    CIniFile ini(SFN_GLOBAL_SETTINGS);
    fontHeight = ini.GetInt("system", "fontHeight", fontHeight);
    langDirectory = ini.GetString("system", "langDirectory", langDirectory);
    uiName = ini.GetString("system", "uiName", uiName);
    startupFolder = ini.GetString("system", "startupFolder", startupFolder);
    if ('/' != startupFolder[startupFolder.length() - 1]) startupFolder += '/';
    fileListType = ini.GetInt("system", "fileListType", fileListType);
    romTrim = ini.GetInt("system", "romTrim", romTrim);
    showHiddenFiles = ini.GetInt("system", "showHiddenFiles", showHiddenFiles);
    enterLastDirWhenBoot = ini.GetInt("system", "enterLastDirWhenBoot", enterLastDirWhenBoot);
    gbaSleepHack = ini.GetInt("system", "gbaSleepHack", gbaSleepHack);
    gbaAutoSave = ini.GetInt("system", "gbaAutoSave", gbaAutoSave);
    Animation = ini.GetInt("system", "Animation", Animation);
    cheats = ini.GetInt("system", "cheats", cheats);
    softreset = ini.GetInt("system", "softreset", softreset);
    saveDir = ini.GetInt("system", "savedir", saveDir);
    dsOnly = ini.GetInt("system", "dsonly", dsOnly);
    boostCpu = ini.GetInt("system", "boostcpu", boostCpu);
    ignoreCrc16 = ini.GetInt("system", "ignorecrc16", ignoreCrc16);
    nightly = ini.GetInt("system", "nightly", nightly);
    debug = ini.GetInt("system", "debug", debug);
    dma = ini.GetInt("system", "dma", dma);
    sdsave = ini.GetInt("system", "sdsave", sdsave);
    safeMode = ini.GetInt("system", "safemode", safeMode);
    show12hrClock = ini.GetInt("system", "Show12hrClock", show12hrClock);
    showCovers = ini.GetInt("system", "showCovers", showCovers);
    playThemeMusic = ini.GetInt("system", "playThemeMusic", playThemeMusic);
    autorunWithLastRom = ini.GetInt("system", "autorunWithLastRom", autorunWithLastRom);
    homebrewreset = ini.GetInt("system", "homebrewreset", homebrewreset);
    resetHotKey = ini.GetInt("system", "resethotkey", resetHotKey);
    screenSwapHotKey = ini.GetInt("system", "screenSwapHotKey", 0);
    phatCol = ini.GetInt("system", "phatCol", phatCol);
    languageOverride = ini.GetInt("system", "languageOverride", languageOverride);
    overlayLanguage = ini.GetInt("system", "overlayLanguage", 0);
    if (overlayLanguage < 0 || static_cast<size_t>(overlayLanguage) >=
                                      sizeof(overlayLanguages) / sizeof(overlayLanguages[0])) {
        overlayLanguage = 0;
    }
    hbStrap = ini.GetInt("system", "hbstrap", hbStrap);
    if (hbStrap < 0 || hbStrap > 2) hbStrap = 0;
    overridePluginDefaults =
            ini.GetInt("system", "overridePluginDefaults", overridePluginDefaults);
    pico = ini.GetInt("system", "pico", pico);
    woodLoader = ini.GetInt("system", "woodLoader", 0) == 1;
    dsiWareUnlaunch = ini.GetInt("system", "dsiWareUnlaunch", dsiWareUnlaunch);
    iconSource = ini.GetInt("system", "icon", iconSource);
    if (iconSource < EIconBuiltIn || iconSource > EIconTheme) iconSource = EIconTheme;
    cardReadDma = ini.GetInt("system", "cardReadDma", cardReadDma);
    fileSortMode = ini.GetInt("system", "fileSortMode", fileSortMode);
    if (fileSortMode < ESortName || fileSortMode > ESortDateDesc)
        fileSortMode = ESortName;
    
    temp = ini.GetString("system", "saveext", ".sav");
    saveExt = (temp == ".sav");
    temp = ini.GetString("system", "scrollSpeed", "fast");
    scrollSpeed = (temp == "slow") ? EScrollSlow
                : (temp == "medium") ? EScrollMedium
                : EScrollFast;
    temp = ini.GetString("system", "viewMode", "icon");
    viewMode = (temp == "list") ? EViewList
            : (temp == "icon") ? EViewIcon
            : (temp == "small") ? EViewSmall
            : (temp == "internal") ? EViewInternal
            : EViewInternal;
    temp = ini.GetString("system", "slot2mode", "ask");
    slot2mode = (temp == "gba") ? ESlot2Gba
            : (temp == "nds") ? ESlot2Nds
            : ESlot2Ask;
    saveSlotOverride = ini.GetInt("system", "saveSlotOverride", saveSlotOverride);
    if (saveSlotOverride < -1 || saveSlotOverride > 3) saveSlotOverride = -1;

    struct stat st;
    if (0 == stat((SFN_CHEATS).c_str(), &st)) cheatDB = true;

    CIniFile iniBacklight(SFN_BACKLIGHT);
    brightness = iniBacklight.GetInt("brightness", "brightness", brightness);
    setBrightness(brightness);
    updateSafeMode();
}

void cGlobalSettings::saveSettings() {
    // the commented code means those parameters are not allow to change in menu
    CIniFile ini(SFN_GLOBAL_SETTINGS);
    // ini.SetInt( "system", "fontHeight", fontHeight );
    ini.SetString("system", "uiName", uiName);
    ini.SetString("system", "langDirectory", langDirectory);
    ini.SetInt("system", "fileListType", fileListType);
    ini.SetInt("system", "romTrim", romTrim);
    ini.SetInt("system", "showHiddenFiles", showHiddenFiles);
    ini.SetInt("system", "gbaSleepHack", gbaSleepHack);
    ini.SetInt("system", "gbaAutoSave", gbaAutoSave);
    ini.SetInt("system", "Animation", Animation);
    ini.SetInt("system", "cheats", cheats);
    ini.SetInt("system", "softreset", softreset);
    ini.SetInt("system", "dma", dma);
    ini.SetInt("system", "sdsave", sdsave);
    ini.SetInt("system", "safemode", safeMode);
    ini.SetInt("system", "savedir", saveDir);
    ini.SetInt("system", "nightly", nightly);
    ini.SetInt("system", "debug", debug);
    ini.SetInt("system", "Show12hrClock", show12hrClock);
    ini.SetInt("system", "showCovers", showCovers);
    ini.SetInt("system", "playThemeMusic", playThemeMusic);
    ini.SetInt("system", "homebrewreset", homebrewreset);
    ini.SetInt("system", "resethotkey", resetHotKey);
    ini.SetInt("system", "screenSwapHotKey", screenSwapHotKey);
    ini.SetInt("system", "dsonly", dsOnly);
    ini.SetInt("system", "boostcpu", boostCpu);
    ini.SetInt("system", "ignorecrc16", ignoreCrc16);
    ini.SetInt("system", "languageOverride", languageOverride);
    ini.SetInt("system", "overlayLanguage", overlayLanguage);
    ini.SetInt("system", "hbstrap", hbStrap);
    ini.SetInt("system", "overridePluginDefaults", overridePluginDefaults);
    ini.SetInt("system", "pico", pico);
    ini.SetInt("system", "woodLoader", woodLoader);
    ini.SetInt("system", "dsiWareUnlaunch", dsiWareUnlaunch);
    ini.SetInt("system", "icon", iconSource);
    ini.SetInt("system", "cardReadDma", cardReadDma);
    ini.SetInt("system", "fileSortMode", fileSortMode);
    ini.SetInt("system", "phatCol", phatCol);
    ini.SetInt("system", "autorunWithLastRom", autorunWithLastRom);
    ini.SetString(
        "system", "saveext",
        saveExt ? ".sav" 
        : ".nds.sav");
    ini.SetString(
        "system", "scrollSpeed",
        (scrollSpeed == EScrollSlow) ? "slow"
        : (scrollSpeed == EScrollMedium) ? "medium"
        : (scrollSpeed == EScrollFast) ? "fast"
        : "fast");
    ini.SetString(
        "system", "viewMode",
        (viewMode == EViewList) ? "list" 
        : (viewMode == EViewIcon) ? "icon" 
        : (viewMode == EViewSmall) ? "small" 
        : (viewMode == EViewInternal) ? "internal"
        : "internal");
    ini.SetString(
        "system", "slot2mode",
        (slot2mode == ESlot2Gba) ? "gba"
        : (slot2mode == ESlot2Nds) ? "nds"
        : (slot2mode == ESlot2Ask) ? "ask"
        : "ask" );
    ini.SetInt("system", "saveSlotOverride", saveSlotOverride);

    ini.SaveIniFile(SFN_GLOBAL_SETTINGS);
    updateSafeMode();
}

void cGlobalSettings::updateSafeMode(void) {
    if (safeMode) {
        fileListType = 0;
        showHiddenFiles = false;
        viewMode = EViewInternal;
    }
}

u32 cGlobalSettings::CopyBufferSize(void) {
    if (font().FontRAM() < 300 * 1024) return 1024 * 1024;
    return 512 * 1024;
}

void cGlobalSettings::nextBrightness(void) {
    fifoSendValue32(FIFO_USER_01, MENU_MSG_BRIGHTNESS_GET);
    while (!fifoCheckValue32(FIFO_USER_01))
        ;
    u32 currentLevel = fifoGetValue32(FIFO_USER_01);
    brightness = (currentLevel + 1) & 3;

    setBrightness(brightness);
    CIniFile ini(SFN_BACKLIGHT);
    ini.SetInt("brightness", "brightness", brightness);
    ini.SaveIniFile(SFN_BACKLIGHT);
}

void cGlobalSettings::setBrightness(u32 level) {
    fifoSendValue32(FIFO_USER_01, MENU_MSG_BRIGHTNESS_SET0 + (brightness & 3));
}
