/*
    mainwnd.cpp
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2007-2009 somebody
    Copyright (C) 2009 yellow wood goblin

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "mainwnd.h"
#include "../../share/fifotool.h"
#include "dbgtool.h"
#include "msgbox.h"
#include "systemfilenames.h"
#include "timer.h"
#include "timetool.h"
#include "windowmanager.h"

#include "datetime.h"

#include "expwnd.h"
#include "exptools.h"
#include "favorites.h"
#include "gbaloader.h"
#include "aboutwnd.h"
#include "helpwnd.h"
#include "inifile.h"
#include "language.h"
#include "progresswnd.h"
#include "rominfownd.h"
#include "romlauncher.h"
#include "pluginmngr.h"
#include "recent.h"
#include "coverwnd.h"
#include "irqs.h"
#include "uisettings.h"
#include "thememusic.h"
#include "fsmngr.h"
#include "themewnd.h"
#include "languagewnd.h"
#include "overlaylanguage.h"

#include <dirent.h>
#include <fat.h>
#include <sys/stat.h>
#include <unistd.h>

#include "launcher/ArgvShortcut.h"
#include "launcher/HomebrewLauncher.h"
#include "launcher/DSpicoLauncher.h"
#include "launcher/NdsBootstrapLauncher.h"
#include "launcher/DsiMenuLauncher.h"
#include "launcher/PassMeLauncher.h"
#include "launcher/Slot1Launcher.h"
#include "launcher/nds_loader_arm9.h"
#include "launcher/ILauncher.h"

using namespace akui;

namespace {
void launchNativeFile(const std::string& path, const std::string& displayName, DSRomInfo& info,
                      bool isMenu, bool favorite) {
    progressWnd().setTipText("Loading " + displayName + "...");
    progressWnd().show();
    progressWnd().setPercent(0);
    const TLaunchResult result = launchRom(path, info, isMenu, favorite ? "yes" : "no");
    progressWnd().setPercent(100);
    progressWnd().hide();
    if (result == ELaunchNoFreeSpace) printSavePreparationError();
}

void launchArgvShortcut(const std::string& shortcut, const std::string& displayName, bool favorite) {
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
    if (arguments.size() == 1) {
        if (homebrew) cRecent::AddToRecent(shortcut);
        const bool isMenu = homebrew && target.substr(target.find_last_of('/') + 1) == "BOOT.NDS";
        launchNativeFile(target, displayName, rominfo, isMenu, favorite);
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
    themeMusic().stop();
    cRecent::AddToRecent(shortcut);
    if (!checkNdsLaunch(runNdsFile(argv.front(), argv.size(), argv.data()))) themeMusic().start();
}

bool canUsePluginHbBootstrap() {
    return fsManager().isDsiSdMode();
}

bool launchPluginFile(const cPluginManager::PluginAssociation& plugin, const std::string& selectedPath) {
    const bool dsiMode = isDSiMode();
    const std::string* launcherPath = &plugin.launcherPath;
    if (dsiMode && !plugin.dsiPath.empty()) {
        launcherPath = &plugin.dsiPath;
    } else if (!dsiMode && !plugin.ntrPath.empty()) {
        launcherPath = &plugin.ntrPath;
    }

    if (launcherPath->empty()) {
        printError(LANG("loader", dsiMode ? "plugin dsi path missing" : "plugin ds path missing"));
        return false;
    }
    if (access(launcherPath->c_str(), F_OK) != 0) {
        printLoaderNotFound(*launcherPath, lang().GetString(
                "loader", "plugin missing", "Install the plugin at this path or correct its INI:"));
        return false;
    }

    const std::string argPath = plugin.useArgv ? selectedPath : "";
    const int homebrewLoader =
            (!gs().overridePluginDefaults && plugin.useNdsBootstrapHb &&
             canUsePluginHbBootstrap()) ? 1 : gs().hbStrap;
    bool launched = false;
    // Plugin files bypass launchRom(), which normally updates Recently Played.
    cRecent::AddToRecent(selectedPath);
    themeMusic().stop();
    switch (homebrewLoader) {
        case 1:
            launched = NdsBootstrapLauncher().launchPlugin(
                    *launcherPath, selectedPath, plugin.useArgv, plugin.useHbArgv);
            break;
        case 2:
            launched = DSpicoLauncher().launchPlugin(*launcherPath, argPath);
            break;
        default: {
            std::vector<const char*> argv;
            argv.push_back(launcherPath->c_str());
            if (plugin.useArgv) {
                argv.push_back(selectedPath.c_str());
            }
            launched = checkNdsLaunch(runNdsFile(argv[0], argv.size(), &argv[0]));
            break;
        }
    }
    if (!launched) themeMusic().start();
    return launched;
}
}  // namespace

cMainWnd::cMainWnd(s32 x, s32 y, u32 w, u32 h, cWindow* parent, const std::string& text)
    : cForm(x, y, w, h, parent, text),
      _mainList(NULL),
      _startMenu(NULL),
      _startButton(NULL),
      _brightnessButton(NULL),
      _folderUpButton(NULL),
      _languageSettingButton(NULL),
      _folderText(NULL),
      _processL(false) {}

cMainWnd::~cMainWnd() {
    delete _folderText;
    delete _folderUpButton;
    delete _brightnessButton;
    delete _startButton;
    delete _startMenu;
    delete _mainList;
    windowManager().removeWindow(this);
}

void cMainWnd::init() {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    COLOR color = 0;
    std::string file("");
    std::string text("");
    CIniFile ini(SFN_UI_SETTINGS);

    // self init
    dbg_printf("mainwnd init() %08x\n", this);
    loadAppearance(SFN_LOWER_SCREEN_BG);
    windowManager().addWindow(this);

    // init game file list
    // waitMs( 2000 );
    _mainList = new cMainList(4, 20, 248, 152, this, "main list");
    _mainList->setRelativePosition(cPoint(4, 20));
    _mainList->init();
    _mainList->selectChanged.connect(this, &cMainWnd::listSelChange);
    _mainList->selectedRowClicked.connect(this, &cMainWnd::onMainListSelItemClicked);
    _mainList->selectedRowHeadClicked.connect(this, &cMainWnd::onMainListSelItemHeadClicked);
    _mainList->directoryChanged.connect(this, &cMainWnd::onFolderChanged);
    _mainList->animateIcons.connect(this, &cMainWnd::onAnimation);
    //_mainList->enterDir( "fat:/" );
    addChildWindow(_mainList);
    dbg_printf("mainlist %08x\n", _mainList);

    // waitMs( 1000 );

    // init start button
    x = ini.GetInt("start button", "x", 0);
    y = ini.GetInt("start button", "y", 172);
    w = ini.GetInt("start button", "w", 48);
    h = ini.GetInt("start button", "h", 10);
    color = ini.GetInt("start button", "textColor", 0x7fff);
    file = ini.GetString("start button", "file", "none");
    text = ini.GetString("start button", "text", "START");
    if (file != "none") {
        file = SFN_UI_CURRENT_DIRECTORY + file;
    }
    if (text == "ini") {
        text = LANG("start menu", "START");
    }
    //_startButton = new cButton( 0, 172, 48, 18, this, " Start" );
    _startButton = new cButton(x, y, w, h, this, text);
    _startButton->setStyle(cButton::press);
    _startButton->setRelativePosition(cPoint(x, y));
    _startButton->loadAppearance(file);
    _startButton->clicked.connect(this, &cMainWnd::startButtonClicked);
    _startButton->setTextColor(color | BIT(15));
    if (!ini.GetInt("start button", "show", 1)) _startButton->hide();
    addChildWindow(_startButton);

    // init brightness button
    x = ini.GetInt("brightness btn", "x", 240);
    y = ini.GetInt("brightness btn", "y", 1);
    w = ini.GetInt("brightness btn", "w", 16);
    h = ini.GetInt("brightness btn", "h", 16);
    _brightnessButton = new cButton(x, y, w, h, this, "");
    _brightnessButton->setRelativePosition(cPoint(x, y));
    _brightnessButton->loadAppearance(SFN_BRIGHTNESS_BUTTON);
    _brightnessButton->pressed.connect(this, &cMainWnd::brightnessButtonClicked);
    addChildWindow(_brightnessButton);

    x = ini.GetInt("folderup btn", "x", 0);
    y = ini.GetInt("folderup btn", "y", 2);
    w = ini.GetInt("folderup btn", "w", 32);
    h = ini.GetInt("folderup btn", "h", 16);
    _folderUpButton = new cButton(x, y, w, h, this, "");
    _folderUpButton->setRelativePosition(cPoint(x, y));
    _folderUpButton->loadAppearance(SFN_FOLDERUP_BUTTON);
    _folderUpButton->setSize(cSize(w, h));
    _folderUpButton->pressed.connect(_mainList, &cMainList::backParentDir);
    addChildWindow(_folderUpButton);

    x = ini.GetInt("folder text", "x", 20);
    y = ini.GetInt("folder text", "y", 2);
    w = ini.GetInt("folder text", "w", 160);
    h = ini.GetInt("folder text", "h", 16);
    _folderText = new cStaticText(x, y, w, h, this, "");
    _folderText->setRelativePosition(cPoint(x, y));
    _folderText->setTextColor(ini.GetInt("folder text", "color", 0));
    addChildWindow(_folderText);

    // init startmenu
    _startMenu = new cStartMenu(160, 40, 61, 108, this, "start menu");
    //_startMenu->setRelativePosition( cPoint(160, 40) );
    _startMenu->init();
    _startMenu->itemClicked.connect(this, &cMainWnd::startMenuItemClicked);
    _startMenu->hide();
    _startMenu->setRelativePosition(_startMenu->position());
    addChildWindow(_startMenu);
    // windowManager().addWindow( _startMenu );
    dbg_printf("startMenu %08x\n", _startMenu);

    arrangeChildren();
}

void cMainWnd::draw() {
    cForm::draw();
}

void cMainWnd::listSelChange(u32 i) {
    refreshCover();
#ifdef DEBUG
    // dbg_printf( "main list item %d\n", i );
    DSRomInfo info;
    if (_mainList->getRomInfo(i, info)) {
        char title[13] = {};
        memcpy(title, info.saveInfo().gameTitle, 12);
        char code[5] = {};
        memcpy(code, info.saveInfo().gameCode, 4);
        u16 crc = swiCRC16(0xffff, ((unsigned char*)&(info.banner())) + 32, 0x840 - 32);
        dbg_printf("%s %s %04x %d %04x/%04x\n", title, code, info.saveInfo().gameCRC,
                   info.isDSRom(), info.banner().crc, crc);
        // dbg_printf("sizeof banner %08x\n", sizeof( info.banner() ) );
    }
#endif  // DEBUG
}

void cMainWnd::refreshCover() {
    if (!gs().showCovers || !uiSettings().supportsCovers) return;

    DSRomInfo info;
    std::string selectedPath = _mainList->getSelectedFullPath();

    bool wasPainting = cIRQ::_vblankStarted;
    if (_mainList->getRomInfo(_mainList->selectedRowId(), info)) {
        coverWindow().update(selectedPath, info);
    } else {
        coverWindow().clear();
    }
    if (wasPainting) irqDisable(IRQ_VBLANK);
    cIRQ::redrawTopScreen();
    if (wasPainting) irqEnable(IRQ_VBLANK);
}

void cMainWnd::startMenuItemClicked(s16 i) {
    dbg_printf("start menu item %d\n", i);
    // messageBox( this, "Power Off", "Are you sure you want to turn off ds?", MB_YES | MB_NO );
    // I wonder where this commented out code was from?

    if (START_MENU_ITEM_FAVORITES_ADD == i) {
        bool ret = cFavorites::AddToFavorites(_mainList->getSelectedFullPath());
        if (ret)  // refresh current directory
            _mainList->enterDir(_mainList->getCurrentDir());
    }

    else if (START_MENU_ITEM_FAVORITES_DELETE == i) {
        bool ret = cFavorites::RemoveFromFavorites(_mainList->getSelectedFullPath());
        if (ret && _mainList->IsFavorites())  // refresh current directory
            _mainList->enterDir(_mainList->getCurrentDir());
    }

    else if (START_MENU_ITEM_SETTING == i) {
        showSettings();
    }

    else if (START_MENU_ITEM_THEMES == i) {
        showThemes();
    }

    else if (START_MENU_ITEM_INFO == i) {
        showFileInfo();
    }

    else if (START_MENU_ITEM_ABOUT == i) {
        CIniFile ini(SFN_UI_SETTINGS);  //(256-)/2,(192-128)/2, 220, 128
        u32 w = 250;
        u32 h = 188;
        w = ini.GetInt("help window", "w", w);
        h = ini.GetInt("help window", "h", h);
        if (w < 250) w = 250;
        if (h < 188) h = 188;
        cAboutWnd* aboutWnd = new cAboutWnd((256 - w) / 2, (192 - h) / 2, w, h, this,
                                            LANG("about window", "title"));
        aboutWnd->doModal();
        delete aboutWnd;
    } else if (START_MENU_ITEM_HELP == i) {
        CIniFile ini(SFN_UI_SETTINGS);
        u32 w = 200;
        u32 h = 160;
        w = ini.GetInt("help window", "w", w);
        h = ini.GetInt("help window", "h", h);
        cHelpWnd* helpWnd = new cHelpWnd((256 - w) / 2, (192 - h) / 2, w, h, this,
                                         LANG("help window", "title"));
        helpWnd->doModal();
        delete helpWnd;
    } else if (START_MENU_ITEM_TOOLS == i) {
        u32 w = 250;
        u32 h = 130;
        cExpWnd expWnd((256 - w) / 2, (192 - h) / 2, w, h, NULL, LANG("exp window", "title"));
        expWnd.doModal();
    }
}

void cMainWnd::startButtonClicked() {
    if (_startMenu->isVisible()) {
        _startMenu->hide();
    } else {
        if (!gs().safeMode) _startMenu->show();
    }
}

void cMainWnd::brightnessButtonClicked() {
    gs().nextBrightness();
}

cWindow& cMainWnd::loadAppearance(const std::string& aFileName) {
    return *this;
}

bool cMainWnd::process(const cMessage& msg) {
    if (_startMenu->isVisible()) return _startMenu->process(msg);

    bool ret = false;

    ret = cForm::process(msg);

    if (!ret) {
        if (msg.id() > cMessage::keyMessageStart && msg.id() < cMessage::keyMessageEnd) {
            ret = processKeyMessage((cKeyMessage&)msg);
        }

        if (msg.id() > cMessage::touchMessageStart && msg.id() < cMessage::touchMessageEnd) {
            ret = processTouchMessage((cTouchMessage&)msg);
        }
    }
    return ret;
}

bool cMainWnd::processKeyMessage(const cKeyMessage& msg) {
    bool ret = false, isL = msg.shift() & cKeyMessage::UI_SHIFT_L;
    bool allow = !gs().safeMode;
    if (msg.id() == cMessage::keyDown) {
        switch (msg.keyCode()) {
            case cKeyMessage::UI_KEY_DOWN:
                _mainList->selectNext();
                ret = true;
                break;
            case cKeyMessage::UI_KEY_UP:
                _mainList->selectPrev();
                ret = true;
                break;

            case cKeyMessage::UI_KEY_LEFT:
                _mainList->selectRow(_mainList->selectedRowId() - _mainList->visibleRowCount());
                ret = true;
                break;

            case cKeyMessage::UI_KEY_RIGHT:
                _mainList->selectRow(_mainList->selectedRowId() + _mainList->visibleRowCount());
                ret = true;
                break;
            case cKeyMessage::UI_KEY_A:
                onKeyAPressed();
                ret = true;
                break;
            case cKeyMessage::UI_KEY_B:
                onKeyBPressed();
                ret = true;
                break;
            case cKeyMessage::UI_KEY_Y:
                if (isL) {
                    showSettings();
                    _processL = false;
                } else {
                    onKeyYPressed();
                }
                ret = true;
                break;
            case cKeyMessage::UI_KEY_X: {
                if (isL) {
                    if (allow) {
                        DSRomInfo rominfo;
                        if (_mainList->getRomInfo(_mainList->selectedRowId(), rominfo) &&
                            rominfo.isDSRom() && !rominfo.isHomebrew()) {
                            cRomInfoWnd::showCheats(_mainList->getSelectedFullPath());
                        }
                    }
                    _processL = false;
                } else {
                    _mainList->enterDir("favorites:/");
                }
                ret = true;
                break;
            }
            case cKeyMessage::UI_KEY_START:
                startButtonClicked();
                ret = true;
                break;
            case cKeyMessage::UI_KEY_SELECT:
                if (isL) {
                    if (allow) _mainList->SwitchShowAllFiles();
                    _processL = false;
                } else {
                    if (allow)
                        _mainList->setViewMode(
                                (cMainList::VIEW_MODE)((_mainList->getViewMode() + 1) % 4));
                }
                ret = true;
                break;
            case cKeyMessage::UI_KEY_L:
                _processL = true;
                ret = true;
                break;
            case cKeyMessage::UI_KEY_R:
                brightnessButtonClicked();
#ifdef DEBUG
                gdi().switchSubEngineMode();
                gdi().present(GE_SUB);
#endif  // DEBUG
                ret = true;
                break;
            default: {
            }
        };
    }
    if (msg.id() == cMessage::keyUp) {
        switch (msg.keyCode()) {
            case cKeyMessage::UI_KEY_L:
                if (_processL) {
                    _mainList->backParentDir();
                    _processL = false;
                }
                ret = true;
                break;
        }
    }
    return ret;
}

bool cMainWnd::processTouchMessage(const cTouchMessage& msg) {
    bool ret = false;

    return ret;
}

void cMainWnd::onKeyYPressed() {
    if (gs().safeMode) return;
    showFileInfo();
}

void cMainWnd::onMainListSelItemClicked(u32 index) {}

void cMainWnd::onMainListSelItemHeadClicked(u32 index) {
    onKeyAPressed();
}

void cMainWnd::onKeyAPressed() {
    launchSelected();
}

void cMainWnd::launchSelected() {
    std::string fullPath = _mainList->getSelectedFullPath();
    std::string romName = _mainList->getSelectedShowName();
    if (fullPath.empty()) return;
    if (fullPath == "dsilauncher:" && _mainList->getCurrentDir().empty()) {
        themeMusic().stop();
        launchDsiMenu();
        return;
    }
    if (fullPath.back() == '/') {
        _mainList->enterDir(fullPath);
        return;
    }
    if (isArgvShortcut(fullPath)) {
        launchArgvShortcut(fullPath, romName, _mainList->IsFavorites());
        return;
    }

    DSRomInfo rominfo;
    if (!_mainList->getRomInfo(_mainList->selectedRowId(), rominfo)) return;
    const cPluginManager::PluginAssociation* plugin = pluginManager().findPlugin(fullPath);

    // rominfo.loadDSRomInfo( fullPath, false );

    if (rominfo.isGbaRom()) {
        if (expansion().IsValid()) {
            CGbaLoader(fullPath).Load(false, false);
        } else if (plugin) {
            launchPluginFile(*plugin, fullPath);
        }
        return;
    }

    if (plugin) {
        launchPluginFile(*plugin, fullPath);
        return;
    }

    if (!rominfo.isDSRom()) return;

    dbg_printf("(%s)\n", fullPath.c_str());
    dbg_printf("%d\n", fullPath[fullPath.size() - 1]);

    launchNativeFile(fullPath, romName, rominfo, rominfo.isHomebrew() && romName == "BOOT.NDS",
                     _mainList->IsFavorites());
}

void cMainWnd::onKeyBPressed() {
    _mainList->backParentDir();
}

void cMainWnd::setParam(void) {
    cSettingWnd settingWnd(0, 0, 252, 188, NULL, LANG("system setting", "title"));

    enum {
        TAB_SYSTEM = 0,
        TAB_INTERFACE,
        TAB_FILES,
        TAB_NDS_BOOTSTRAP,
        TAB_OTHER
    };

    // System: settings that affect the menu itself or require a restart.
    std::vector<std::string> _values;
    // Language opens its own list selector; show the currently configured language here.
    _languageSettingButton =
            settingWnd.addSettingButton(LANG("language", "text"), gs().langDirectory);
    _languageSettingButton->clicked.connect(this, &cMainWnd::showLanguageSelector);

    // reset hotkey
    _values.clear();
    _values.push_back(LANG("resethotkey", "0"));
    _values.push_back(LANG("resethotkey", "1"));
    _values.push_back(LANG("resethotkey", "2"));
    _values.push_back(LANG("resethotkey", "3"));
    _values.push_back(LANG("resethotkey", "4"));
    _values.push_back(LANG("resethotkey", "5"));
    _values.push_back(LANG("resethotkey", "6"));
    settingWnd.addSettingItem(LANG("resethotkey", "text"), _values, gs().resetHotKey);

    _values.clear();
    _values.push_back(LANG("gba settings", "modeask"));
    _values.push_back(LANG("gba settings", "modegba"));
    _values.push_back(LANG("gba settings", "modends"));
    const size_t systemSlot2Item = 2;
    settingWnd.addSettingItem(LANG("gba settings", "mode"), _values, gs().slot2mode);

    _values = {"L+R+Up+X", "L+R+Up", "L+R+X", LANG("resethotkey", "6")};
    const size_t screenSwapHotKeyItem = 3;
    settingWnd.addSettingItem(LANG("resethotkey", "Screen Swap Hotkey"), _values,
                              gs().screenSwapHotKey);

    // Interface: the appearance and behaviour of the file browser.
    settingWnd.addSettingTab(LANG("interface settings", "title"));
    size_t scrollSpeed = 0;
    switch (gs().scrollSpeed) {
        case cGlobalSettings::EScrollFast:
            scrollSpeed = 0;
            break;
        case cGlobalSettings::EScrollMedium:
            scrollSpeed = 1;
            break;
        case cGlobalSettings::EScrollSlow:
            scrollSpeed = 2;
            break;
    }
    _values.clear();
    _values.push_back(LANG("interface settings", "oldschool"));
    _values.push_back(LANG("interface settings", "modern"));
    _values.push_back(LANG("interface settings", "internal"));
    _values.push_back(LANG("interface settings", "small"));
    settingWnd.addSettingItem(LANG("interface settings", "filelist style"), _values, gs().viewMode);
    _values.clear();
    _values.push_back(LANG("scrolling", "fast"));
    _values.push_back(LANG("scrolling", "medium"));
    _values.push_back(LANG("scrolling", "slow"));
    settingWnd.addSettingItem(LANG("interface settings", "scrolling speed"), _values, scrollSpeed);
    _values.clear();
    _values.push_back(lang().GetString("interface settings", "theme icons", "Theme Icons"));
    _values.push_back(lang().GetString("interface settings", "global icons", "Global Icons"));
    _values.push_back(lang().GetString("interface settings", "built in icons", "Built-in icons"));
    size_t iconSourceSelection =
            (gs().iconSource == cGlobalSettings::EIconTheme) ? 0
            : (gs().iconSource == cGlobalSettings::EIconGlobal) ? 1
                                                               : 2;
    settingWnd.addSettingItem(
            lang().GetString("interface settings", "icon source", "Icon source"),
            _values, iconSourceSelection);
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    settingWnd.addSettingItem(LANG("interface settings", "animation"), _values, gs().Animation);
    settingWnd.addSettingItem(LANG("interface settings", "12 hour"), _values, gs().show12hrClock);
    settingWnd.addSettingItem(LANG("interface settings", "covers"), _values, gs().showCovers);
    settingWnd.addSettingItem(lang().GetString("interface settings", "theme music", "Theme music"),
                              _values, gs().playThemeMusic);

    // File system: file visibility, filtering, and save-file handling.
    settingWnd.addSettingTab(LANG("file settings", "title"));
    _values.clear();
    for (size_t ii = 0; ii < 3; ++ii) {
        std::string itemName = formatString("item%d", ii);
        _values.push_back(LANG("filelist type", itemName));
    }
    settingWnd.addSettingItem(LANG("filelist type", "text"), _values, gs().fileListType);
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    settingWnd.addSettingItem(LANG("file settings", "show hidden files"), _values, gs().showHiddenFiles);
    _values.clear();
    _values.push_back(".nds.sav");
    _values.push_back(".sav");
    settingWnd.addSettingItem(LANG("file settings", "save extension"), _values, gs().saveExt);
    _values.clear();
    _values.push_back(LANG("message box", "no"));
    _values.push_back(LANG("message box", "yes"));
    settingWnd.addSettingItem(LANG("file settings", "use saves folder"), _values, gs().saveDir);
    _values.clear();
    _values.push_back(LANG("file settings", "sort name"));
    _values.push_back(LANG("file settings", "sort game title"));
    _values.push_back(LANG("file settings", "sort date asc"));
    _values.push_back(LANG("file settings", "sort date desc"));
    settingWnd.addSettingItem(LANG("file settings", "sort by"), _values, gs().fileSortMode);

    // Game loader: keep all loader and compatibility settings together.
    settingWnd.addSettingTab(LANG("setting window", "game loader"));
    size_t ndsItem = 0;
    size_t ndsLoaderItem = (size_t)-1;
    size_t ndsVersionItem;
    size_t ndsDsModeItem;
    size_t ndsBoostCpuItem;
    size_t ndsCardDmaItem;
    size_t ndsLanguageOverrideItem;
    size_t ndsOverlayLanguageItem;
    size_t ndsPhatColorItem = (size_t)-1;
    size_t ndsDsiWareBooterItem = (size_t)-1;
    size_t ndsHomebrewLoaderItem = (size_t)-1;

    if (fsManager().isFlashcart()) {
        _values.clear();
        _values.push_back("nds-bootstrap");
        _values.push_back("Pico-Loader");
        ndsLoaderItem = ndsItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "loader"), _values, gs().pico);
    }

    _values.clear();
    _values.push_back(LANG("nds bootstrap", "release"));
    _values.push_back(LANG("nds bootstrap", "nightly"));
    ndsVersionItem = ndsItem++;
    settingWnd.addSettingItem(LANG("nds bootstrap", "text"), _values, gs().nightly);

    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    ndsDsModeItem = ndsItem++;
    settingWnd.addSettingItem(LANG("nds bootstrap", "dsmode"), _values, gs().dsOnly);
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    ndsBoostCpuItem = ndsItem++;
    settingWnd.addSettingItem(LANG("nds bootstrap", "boostcpu"), _values, gs().boostCpu);
    _values.clear();
    _values.push_back(LANG("switches", "Auto"));
    _values.push_back(LANG("switches", "Enable"));
    _values.push_back(LANG("switches", "Disable"));
    ndsCardDmaItem = ndsItem++;
    settingWnd.addSettingItem(LANG("nds bootstrap", "carddma"), _values, gs().cardReadDma);
    _values.clear();
    _values.push_back(LANG("override", "0"));
    _values.push_back(LANG("override", "1"));
    _values.push_back(LANG("override", "2"));
    _values.push_back(LANG("override", "3"));
    _values.push_back(LANG("override", "4"));
    _values.push_back(LANG("override", "5"));
    _values.push_back(LANG("override", "6"));
    _values.push_back(LANG("override", "7"));
    _values.push_back(LANG("override", "8"));
    ndsLanguageOverrideItem = ndsItem++;
    settingWnd.addSettingItem(LANG("override", "text"), _values, gs().languageOverride);

    _values.clear();
    for (const auto& language : overlayLanguages) {
        _values.push_back(lang().GetString("overlay language", language.code, language.label));
    }
    ndsOverlayLanguageItem = ndsItem++;
    settingWnd.addSettingItem(
            lang().GetString("overlay language", "text", "Overlay Language"), _values,
            gs().overlayLanguage);

    if (isDSiMode()) {
        _values.clear();
        _values.push_back(LANG("switches", "Disable"));
        _values.push_back(LANG("switches", "Enable"));
        ndsPhatColorItem = ndsItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "phatCol"), _values, gs().phatCol);
    }

    if (isDSiMode()) {
        _values.clear();
        _values.push_back(lang().GetString("nds bootstrap", "nds-bootstrap", "nds-bootstrap"));
        _values.push_back(lang().GetString("nds bootstrap", "Unlaunch", "Unlaunch"));
        ndsDsiWareBooterItem = ndsItem++;
        settingWnd.addSettingItem(
                lang().GetString("nds bootstrap", "dsiware booter", "DSiWare booter"),
                _values, gs().dsiWareUnlaunch);
    }

    _values.clear();
    _values.push_back(LANG("patches", "default"));
    _values.push_back(LANG("patches", "ndshb"));
    _values.push_back("Pico-Loader");
    ndsHomebrewLoaderItem = ndsItem++;
    settingWnd.addSettingItem(LANG("patches", "hbstrap"), _values, gs().hbStrap);

    // Other: game compatibility, cheats, and launch convenience settings.
    settingWnd.addSettingTab(LANG("gba settings", "title"));
    size_t otherItem = 0;
    size_t otherIgnoreCrcItem = otherItem++;
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    settingWnd.addSettingItem(LANG("nds bootstrap", "ignorecrc16"), _values, gs().ignoreCrc16);

    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    size_t otherCheatsItem = otherItem++;
    settingWnd.addSettingItem(LANG("patches", "cheating system"), _values, gs().cheats);
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back("0");
    _values.push_back("1");
    _values.push_back("2");
    _values.push_back("3");
    size_t otherSaveSlotItem = otherItem++;
    settingWnd.addSettingItem(LANG("gba settings", "save slot"), _values,
                              gs().saveSlotOverride + 1);
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    size_t otherAutorunItem = otherItem++;
    settingWnd.addSettingItem(LANG("autorun", "text"), _values, gs().autorunWithLastRom);
    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    size_t otherOverridePluginDefaultsItem = otherItem++;
    settingWnd.addSettingItem(LANG("gba settings", "override plugin defaults"), _values,
                              gs().overridePluginDefaults);

    u32 ret = settingWnd.doModal();
    if (ID_CANCEL == ret) {
        _languageSettingButton = NULL;
        return;
    }

    // System
    gs().resetHotKey = settingWnd.getItemSelection(TAB_SYSTEM, 1);
    gs().screenSwapHotKey = settingWnd.getItemSelection(TAB_SYSTEM, screenSwapHotKeyItem);
    gs().slot2mode = settingWnd.getItemSelection(TAB_SYSTEM, systemSlot2Item);

    // Interface
    switch (settingWnd.getItemSelection(TAB_INTERFACE, 1)) {
        case 0:
            gs().scrollSpeed = cGlobalSettings::EScrollFast;
            break;
        case 1:
            gs().scrollSpeed = cGlobalSettings::EScrollMedium;
            break;
        case 2:
            gs().scrollSpeed = cGlobalSettings::EScrollSlow;
            break;
    }
    gs().viewMode = settingWnd.getItemSelection(TAB_INTERFACE, 0);
    switch (settingWnd.getItemSelection(TAB_INTERFACE, 2)) {
        case 0:
            gs().iconSource = cGlobalSettings::EIconTheme;
            break;
        case 1:
            gs().iconSource = cGlobalSettings::EIconGlobal;
            break;
        default:
            gs().iconSource = cGlobalSettings::EIconBuiltIn;
            break;
    }
    gs().Animation = settingWnd.getItemSelection(TAB_INTERFACE, 3);
    gs().show12hrClock = settingWnd.getItemSelection(TAB_INTERFACE, 4);
    gs().showCovers = settingWnd.getItemSelection(TAB_INTERFACE, 5);
    gs().playThemeMusic = settingWnd.getItemSelection(TAB_INTERFACE, 6);

    // File system
    gs().fileListType = settingWnd.getItemSelection(TAB_FILES, 0);
    gs().showHiddenFiles = settingWnd.getItemSelection(TAB_FILES, 1);
    gs().saveExt = settingWnd.getItemSelection(TAB_FILES, 2);
    gs().saveDir = settingWnd.getItemSelection(TAB_FILES, 3);
    gs().fileSortMode = settingWnd.getItemSelection(TAB_FILES, 4);

    // Loader settings
    gs().nightly = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsVersionItem);
    gs().dsOnly = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsDsModeItem);
    gs().boostCpu = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsBoostCpuItem);
    gs().cardReadDma = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsCardDmaItem);
    gs().languageOverride =
            settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsLanguageOverrideItem);
    gs().overlayLanguage =
            settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsOverlayLanguageItem);

    if (fsManager().isFlashcart()) {
        gs().pico = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsLoaderItem);
    }
    if (isDSiMode()) {
        gs().phatCol = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsPhatColorItem);
    }
    if (ndsDsiWareBooterItem != (size_t)-1) {
        gs().dsiWareUnlaunch =
                settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsDsiWareBooterItem);
    }
    gs().hbStrap = settingWnd.getItemSelection(TAB_NDS_BOOTSTRAP, ndsHomebrewLoaderItem);

    // Other
    gs().ignoreCrc16 = settingWnd.getItemSelection(TAB_OTHER, otherIgnoreCrcItem);
    gs().cheats = settingWnd.getItemSelection(TAB_OTHER, otherCheatsItem);
    gs().saveSlotOverride = settingWnd.getItemSelection(TAB_OTHER, otherSaveSlotItem) - 1;
    gs().autorunWithLastRom = settingWnd.getItemSelection(TAB_OTHER, otherAutorunItem);
    gs().overridePluginDefaults =
            settingWnd.getItemSelection(TAB_OTHER, otherOverridePluginDefaultsItem);

    gs().saveSettings();
    _mainList->setViewMode((cMainList::VIEW_MODE)gs().viewMode);
    _languageSettingButton = NULL;
}

void cMainWnd::showSettings(void) {
    if (gs().safeMode) return;
    u8 currentFileListType = gs().fileListType, currentShowHiddenFiles = gs().showHiddenFiles;
    int currentIconSource = gs().iconSource;
    int currentFileSortMode = gs().fileSortMode;
    bool currentShowCovers = gs().showCovers;
    bool currentThemeMusic = gs().playThemeMusic;
    setParam();
    if (gs().playThemeMusic != currentThemeMusic) {
        if (gs().playThemeMusic) {
            themeMusic().start();
        } else {
            themeMusic().stop();
        }
    }
    bool reloadedList = gs().fileListType != currentFileListType ||
                        gs().showHiddenFiles != currentShowHiddenFiles ||
                        gs().iconSource != currentIconSource ||
                        gs().fileSortMode != currentFileSortMode;
    if (reloadedList) {
        _mainList->enterDir(_mainList->getCurrentDir());
    }
    if (gs().showCovers != currentShowCovers) {
        if (gs().showCovers) {
            // Load the presently selected item immediately when re-enabled.
            refreshCover();
        } else {
            bool wasPainting = cIRQ::_vblankStarted;
            if (wasPainting) irqDisable(IRQ_VBLANK);
            coverWindow().clear();
            cIRQ::redrawTopScreen();
            if (wasPainting) irqEnable(IRQ_VBLANK);
        }
    }
}

void cMainWnd::showThemes(void) {
    if (gs().safeMode) return;

    const u32 w = 256;
    const u32 h = 179;
    cThemeWnd themeWnd((256 - w) / 2, (192 - h) / 2, w, h, NULL,
                       LANG("theme selector", "Themes"));
    if (themeWnd.doModal() != ID_OK) return;

    const std::string selectedTheme = themeWnd.selectedTheme();
    if (selectedTheme.empty() || strcasecmp(selectedTheme.c_str(), gs().uiName.c_str()) == 0)
        return;

    const std::string restartPrompt =
            formatString(LANG("theme selector", "Restart now to apply theme '%s'? Choose No to keep the current theme.").c_str(),
                         selectedTheme.c_str());
    const u32 result = messageBox(this, LANG("theme selector", "Theme changed"), restartPrompt,
                                  MB_YES | MB_NO);
    if (result == ID_YES) {
        gs().uiName = selectedTheme;
        gs().saveSettings();

        const std::string launcherPath =
                fsManager().resolveSystemPath("/_nds/akmenunext/launcher.nds");
        themeMusic().stop();
        if (!HomebrewLauncher().launchRom(launcherPath, "", 0, 0, 0, 0)) themeMusic().start();
    }
}

void cMainWnd::showLanguageSelector(void) {
    chooseLanguage(false);
}

void cMainWnd::showLanguageSelectorOnFirstRun() {
    chooseLanguage(true);
}

void cMainWnd::chooseLanguage(bool skipRestartConfirmation) {
    const u32 w = 224;
    const u32 h = 179;
    cLanguageWnd languageWnd((256 - w) / 2, (192 - h) / 2, w, h, NULL,
                             LANG("language", "text"), installedLanguages(), gs().langDirectory);
    if (languageWnd.doModal() != ID_OK) return;

    const std::string selectedLanguage = languageWnd.selectedLanguage();
    if (selectedLanguage.empty()) return;

    if (!skipRestartConfirmation) {
        if (strcasecmp(selectedLanguage.c_str(), gs().langDirectory.c_str()) == 0) return;

        const u32 result = messageBox(this, LANG("language changed", "title"),
                                      LANG("language changed", "text"), MB_YES | MB_NO);
        if (result != ID_YES) return;
    }

    gs().langDirectory = selectedLanguage;
    gs().saveSettings();
    if (_languageSettingButton) _languageSettingButton->setText(gs().langDirectory);

    const std::string launcherPath =
            fsManager().resolveSystemPath("/_nds/akmenunext/launcher.nds");
    themeMusic().stop();
    if (!HomebrewLauncher().launchRom(launcherPath, "", 0, 0, 0, 0)) themeMusic().start();
}

void cMainWnd::showFileInfo() {
    DSRomInfo rominfo;
    if (!_mainList->getRomInfo(_mainList->selectedRowId(), rominfo)) {
        return;
    }

    dbg_printf("show '%s' info\n", _mainList->getSelectedFullPath().c_str());

    CIniFile ini(SFN_UI_SETTINGS);  //(256-)/2,(192-128)/2, 220, 128
    u32 w = 240;
    u32 h = 144;
    w = ini.GetInt("rom info window", "w", w);
    h = ini.GetInt("rom info window", "h", h);

    cRomInfoWnd* romInfoWnd =
            new cRomInfoWnd((256 - w) / 2, (192 - h) / 2, w, h, this, LANG("rom info", "title"));
    std::string showName = _mainList->getSelectedShowName();
    std::string fullPath = _mainList->getSelectedFullPath();
    romInfoWnd->setFileInfo(fullPath, showName);
    romInfoWnd->setRomInfo(rominfo);
    romInfoWnd->doModal();
    rominfo = romInfoWnd->getRomInfo();
    _mainList->setRomInfo(_mainList->selectedRowId(), rominfo);

    delete romInfoWnd;
}

void cMainWnd::onFolderChanged() {
    resetInputIdle();
    refreshCover();
    std::string dirShowName = _mainList->getCurrentDir();
    if ("favorites:/" != dirShowName && "recent:/" != dirShowName && "slot2:/" == _mainList->getSelectedFullPath()) {
        u8 chk = 0;
        for (u32 i = 0xA0; i < 0xBD; ++i) {
            chk = chk - *(u8*)(0x8000000 + i);
        }
        chk = (chk - 0x19) & 0xff;
        if (chk != GBA_HEADER.complement) {
            dbg_printf("chk %02x header checksum %02x\n", chk, GBA_HEADER.complement);
            std::string title = LANG("no gba card", "title");
            std::string text = LANG("no gba card", "text");
            messageBox(NULL, title, text, MB_OK);
            _mainList->enterDir("...");
            _mainList->selectRow(_mainList->Slot2());
            return;
        }

        int mode = gs().slot2mode;
        if (mode == cGlobalSettings::ESlot2Ask) {
            if (ID_YES == messageBox(NULL, LANG("gba settings", "mode"),
                                     LANG("gba settings", "modetext"), MB_YES_NO)) {
                mode = cGlobalSettings::ESlot2Nds;
            } else {
                mode = cGlobalSettings::ESlot2Gba;
            }
        }
        if (mode == cGlobalSettings::ESlot2Nds) {
            themeMusic().stop();
            if (!PassMeLauncher().launchRom("slot2:/", "", 0, 0, 0, 0)) themeMusic().start();
        } else {
            themeMusic().stop();
            CGbaLoader::StartGBA();
            themeMusic().start();
        }
    }
    if ("favorites:/" != dirShowName && "recent:/" != dirShowName && "slot1:/" == _mainList->getSelectedFullPath()) {
        themeMusic().stop();
        if (!Slot1Launcher().launchRom("slot1:/", "", 0, 0, 0, 0)) themeMusic().start();
    }

    dbg_printf("%s\n", _mainList->getSelectedFullPath().c_str());

    _folderText->setText(dirShowName);
}

void cMainWnd::onAnimation(bool& anAllow) {
    if (_startMenu->isVisible())
        anAllow = false;
    else if (windowManager().currentWindow() != this)
        anAllow = false;
}

cWindow* cMainWnd::windowBelow(const cPoint& p) {
    cWindow* wbp = cForm::windowBelow(p);
    if (_startMenu->isVisible() && wbp != _startButton) wbp = _startMenu;
    return wbp;
}
