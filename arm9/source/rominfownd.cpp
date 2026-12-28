/*
    rominfownd.cpp
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2007-2009 somebody
    Copyright (C) 2009 yellow wood goblin

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "rominfownd.h"
#include <sys/stat.h>
#include <time.h>
#include "cheatwnd.h"
#include "gbaloader.h"
#include "globalsettings.h"
#include "language.h"
#include "msgbox.h"
#include "systemfilenames.h"
#include "uisettings.h"
#include "unicode.h"
#include "windowmanager.h"

using namespace akui;

cRomInfoWnd::cRomInfoWnd(s32 x, s32 y, u32 w, u32 h, cWindow* parent, const std::string& text)
    : cForm(x, y, w, h, parent, text),
      _buttonOK(0, 0, 46, 18, this, "\x01 OK"),
      _buttonSaveType(0, 0, 76, 18, this, "\x04 Save Type"),
      _buttonFlash(0, 0, 46, 18, this, "\x03 to NOR"),
      _buttonCopy(0, 0, 46, 18, this, "\x05 to RAM"),
      _buttonCheats(0, 0, 46, 18, this, "\x03 Cheats"),
      _settingWnd(NULL) {
    s16 buttonY = size().y - _buttonOK.size().y - 4;

    _buttonOK.setStyle(cButton::press);
    _buttonOK.setText("\x01 " + LANG("setting window", "ok"));
    _buttonOK.setTextColor(uis().buttonTextColor);
    _buttonOK.loadAppearance(SFN_BUTTON3);
    _buttonOK.clicked.connect(this, &cRomInfoWnd::onOK);
    addChildWindow(&_buttonOK);

    s16 nextButtonX = size().x;

    s16 buttonPitch = _buttonOK.size().x + 8;
    nextButtonX -= buttonPitch;

    _buttonOK.setRelativePosition(cPoint(nextButtonX, buttonY));

    _buttonSaveType.setStyle(cButton::press);
    _buttonSaveType.setText("\x04 " + LANG("setting window", "savetype"));
    _buttonSaveType.setTextColor(uis().buttonTextColor);
    _buttonSaveType.loadAppearance(SFN_BUTTON4);
    _buttonSaveType.clicked.connect(this, &cRomInfoWnd::pressSaveType);
    addChildWindow(&_buttonSaveType);

    buttonPitch = _buttonSaveType.size().x + 8;
    s16 nextButtonXone = nextButtonX - buttonPitch;

    _buttonSaveType.setRelativePosition(cPoint(nextButtonXone, buttonY));

    _buttonCheats.setStyle(cButton::press);
    _buttonCheats.setText("\x03 " + LANG("cheats", "title"));
    _buttonCheats.setTextColor(uis().buttonTextColor);
    _buttonCheats.loadAppearance(SFN_BUTTON3);
    _buttonCheats.clicked.connect(this, &cRomInfoWnd::pressCheats);
    addChildWindow(&_buttonCheats);

    buttonPitch = _buttonCheats.size().x + 8;
    nextButtonXone -= buttonPitch;

    _buttonCheats.setRelativePosition(cPoint(nextButtonXone, buttonY));

    _buttonFlash.setStyle(cButton::press);
    _buttonFlash.setText("\x03 " + LANG("exp window", "flash to nor"));
    _buttonFlash.setTextColor(uis().buttonTextColor);
    _buttonFlash.loadAppearance(SFN_BUTTON3);
    _buttonFlash.clicked.connect(this, &cRomInfoWnd::pressFlash);
    addChildWindow(&_buttonFlash);

    buttonPitch = _buttonFlash.size().x + 8;
    nextButtonX -= buttonPitch;

    _buttonFlash.setRelativePosition(cPoint(nextButtonX, buttonY));

    _buttonCopy.setStyle(cButton::press);
    _buttonCopy.setText("\x05 " + LANG("exp window", "copy to psram"));
    _buttonCopy.setTextColor(uis().buttonTextColor);
    _buttonCopy.loadAppearance(SFN_BUTTON3);
    _buttonCopy.clicked.connect(this, &cRomInfoWnd::pressCopy);
    addChildWindow(&_buttonCopy);

    buttonPitch = _buttonCopy.size().x + 8;
    nextButtonX -= buttonPitch;

    _buttonCopy.setRelativePosition(cPoint(nextButtonX, buttonY));

    loadAppearance("");
    arrangeChildren();
}

cRomInfoWnd::~cRomInfoWnd() {}

void cRomInfoWnd::draw() {
    _renderDesc.draw(windowRectangle(), _engine);

    _romInfo.drawDSRomIcon(position().x + 8, position().y + 24, selectedEngine(), false);

    gdi().setPenColor(uiSettings().formTextColor, selectedEngine());
    gdi().textOutRect(position().x + 48, position().y + 22, size().x - 40, 40, _romInfoText.c_str(),
                      selectedEngine());

    gdi().textOutRect(position().x + 8, position().y + 64, size().x - 8, 40, _filenameText.c_str(),
                      selectedEngine());
    gdi().textOutRect(position().x + 8, position().y + 64 + 14, size().x - 8, 40,
                      _fileDateText.c_str(), selectedEngine());
    gdi().textOutRect(position().x + 8, position().y + 64 + 14 + 14, size().x - 8, 40,
                      _fileSizeText.c_str(), selectedEngine());
    gdi().textOutRect(position().x + 8, position().y + 64 + 14 + 14 + 14, size().x - 8, 40,
                      _saveTypeText.c_str(), selectedEngine());

    cForm::draw();
}

bool cRomInfoWnd::process(const akui::cMessage& msg) {
    bool ret = false;

    ret = cForm::process(msg);

    if (!ret) {
        if (msg.id() > cMessage::keyMessageStart && msg.id() < cMessage::keyMessageEnd) {
            ret = processKeyMessage((cKeyMessage&)msg);
        }
    }
    return ret;
}

bool cRomInfoWnd::processKeyMessage(const cKeyMessage& msg) {
    bool ret = false;
    if (msg.id() == cMessage::keyDown) {
        switch (msg.keyCode()) {
            case cKeyMessage::UI_KEY_A:
            case cKeyMessage::UI_KEY_B:
                onOK();
                ret = true;
                break;
            case cKeyMessage::UI_KEY_Y:
                pressSaveType();
                ret = true;
                break;
            case cKeyMessage::UI_KEY_X:
                if (_buttonCheats.isVisible()) {
                    pressCheats();
                } else if (_buttonFlash.isVisible()) {
                    pressFlash();
                }
                ret = true;
                break;
            case cKeyMessage::UI_KEY_L:
                pressCopy();
                ret = true;
                break;
            default: {
            }
        };
    }

    return ret;
}

cWindow& cRomInfoWnd::loadAppearance(const std::string& aFileName) {
    _renderDesc.loadData(SFN_FORM_TITLE_L, SFN_FORM_TITLE_R, SFN_FORM_TITLE_M);
    _renderDesc.setTitleText(_text);
    return *this;
}

static std::string getFriendlyFileSizeString(u64 size) {
    std::string fileSize;
    std::string sizeUnit;
    if (size < 1024) {
        fileSize = formatString("%d", size);
        sizeUnit = " Byte";
    } else {
        u32 divider;
        if (size < 1024 * 1024) {
            divider = 1024;
            sizeUnit = " KB";
        } else if (size < 1024 * 1024 * 1024) {
            divider = 1024 * 1024;
            sizeUnit = " MB";
        } else {
            divider = 1024 * 1024 * 1024;
            sizeUnit = " GB";
        }
        fileSize = formatString("%d.%02d", (u32)(size / divider),
                                (u32)((size * 100 + (divider >> 1)) / divider % 100));
    }
    return fileSize + sizeUnit;
}

void cRomInfoWnd::setFileInfo(const std::string& fullName, const std::string& showName) {
    _fullName = fullName;

    if ("" == showName) {
        dbg_printf("show name %s\n", showName.c_str());
        return;
    }

    struct stat st;
    if (-1 == stat(fullName.c_str(), &st)) {
        return;
    }

    if ("fat:/" == fullName || "sd:/" == fullName) {
        return;
    }

    if (showName.size() > 0 && '/' == showName[showName.size() - 1])
        _filenameText = showName.substr(0, showName.size() - 1);
    else
        _filenameText = showName;

    // dbg_printf("st.st_mtime %d\n", st.st_mtime );
    // struct tm * filetime = localtime(&st.st_mtime);

    struct tm* filetime = gmtime(&st.st_mtime);

    _fileDateText = formatString(LANG("rom info", "file date").c_str(), filetime->tm_year + 1900,
                                 filetime->tm_mon + 1, filetime->tm_mday, filetime->tm_hour,
                                 filetime->tm_min, filetime->tm_sec);

    dbg_printf("st.st_mtime %d\n", (u32)st.st_mtime);
    dbg_printf("%d-%d-%d %02d:%02d:%02d\n", filetime->tm_year + 1900, filetime->tm_mon + 1,
               filetime->tm_mday, filetime->tm_hour, filetime->tm_min, filetime->tm_sec);

    _fileSizeText = formatString(LANG("rom info", "file size").c_str(),
                                 getFriendlyFileSizeString(st.st_size).c_str());
    _size = st.st_size;
}

void cRomInfoWnd::setRomInfo(const DSRomInfo& romInfo) {
    _romInfo = romInfo;
    const bool isGbaRom = _romInfo.isGbaRom();

    _romInfoText = unicode_to_local_string(_romInfo.banner().titles[gs().language], 128, NULL);

    _buttonSaveType.hide();
    _buttonFlash.hide();
    _buttonCopy.hide();
    _buttonCheats.hide();
    if (_romInfo.isDSRom() && (!_romInfo.isHomebrew() || _romInfo.isDSiWare())) {
        const char* stLangStrings[] = {"Unknown", "No Save", "4K", "64K", "512K", "2M", "4M", "8M",
                                       "Unknown", "Unknown", "1M", "16M", "32M",  "64M"};
        if (_romInfo.saveInfo().saveType < sizeof(stLangStrings) / sizeof(char*)) {
            _saveTypeText = formatString(
                    LANG("rom info", "save type").c_str(),
                    LANG("save type", stLangStrings[_romInfo.saveInfo().saveType]).c_str());
        } else
            _saveTypeText = "";
        addCode();
        _buttonSaveType.show();
        if (!_romInfo.isHomebrew() && gs().cheatDB) _buttonCheats.show();
    } else if (isGbaRom) {
        _buttonFlash.show();
        _buttonSaveType.setText("\x03 " + LANG("exp window", "flash to nor"));
        if (CGbaLoader::CheckPSRAM(_size)) _buttonCopy.show();
        addCode();
    }
}

const DSRomInfo& cRomInfoWnd::getRomInfo() {
    return _romInfo;
}

void cRomInfoWnd::onOK() {
    cForm::onOK();
}

void cRomInfoWnd::onShow() {
    centerScreen();
}

#define ITEM_SAVETYPE 0, 0

#define ITEM_CHEATS 1, 0
#define ITEM_SAVESLOT 1, 1
#define ITEM_ICON 1, 2

void cRomInfoWnd::pressSaveType(void) {
    if (!_romInfo.isDSRom() || (_romInfo.isHomebrew() && !_romInfo.isDSiWare())) return;

    cSettingWnd settingWnd(0, 0, 252, 188, this, LANG("save type", "tab1"));
    std::vector<std::string> _values;
    _values.push_back(LANG("save type", "Unknown"));
    _values.push_back(LANG("save type", "No Save"));
    _values.push_back(LANG("save type", "4K"));
    _values.push_back(LANG("save type", "64K"));
    _values.push_back(LANG("save type", "512K"));
    _values.push_back(LANG("save type", "1M"));
    _values.push_back(LANG("save type", "2M"));
    _values.push_back(LANG("save type", "4M"));
    _values.push_back(LANG("save type", "8M"));
    _values.push_back(LANG("save type", "16M"));
    _values.push_back(LANG("save type", "32M"));
    _values.push_back(LANG("save type", "64M"));
    settingWnd.addSettingItem(
            LANG("save type", "text"), _values,
            cSaveManager::SaveTypeToDisplaySaveType((SAVE_TYPE)_romInfo.saveInfo().saveType));
    size_t nextFirstTabItem = 1;
    const bool hasLoaderSetting =
            fsManager().isFlashcart() &&
            (!_romInfo.isDSiWare() || _fullName.compare(0, 5, "fat:/") == 0);
    const bool woodEligible = canUseWoodLoader(fsManager().isFlashcart(), isDSiMode(),
            _fullName.compare(0, 5, "fat:/") == 0, _romInfo.isDSiWare(), _romInfo.isNdz());
    const u8 storedLoader = _romInfo.saveInfo().getLoader();
    size_t loaderItem = (size_t)-1;
    size_t nightlyItem = (size_t)-1;
    size_t dsmodeItem = (size_t)-1;
    size_t boostcpuItem = (size_t)-1;
    size_t cardreaddmaItem = (size_t)-1;
    size_t asyncCardReadItem = (size_t)-1;

    if (hasLoaderSetting){
        _values.clear();
        _values.push_back("Pico-Loader");
        _values.push_back("nds-bootstrap");
        _values.push_back(LANG("save type", "default"));
        if (woodEligible)
            _values.push_back("Wood Loader");
        loaderItem = nextFirstTabItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "loader"), _values,
                                  !woodEligible && storedLoader == RetailWood ? static_cast<u8>(RetailGlobal) : storedLoader);
    }

    const bool usesWood = woodEligible && (storedLoader == RetailWood ||
                                          (storedLoader == RetailGlobal && gs().woodLoader));
    if (_fullName.compare(0, 4, "sd:/") == 0 ||
        (!usesWood && !gs().pico && (storedLoader == RetailGlobal || storedLoader == RetailWood)) ||
        storedLoader == RetailBootstrap) {
        _values.clear();
        _values.push_back(LANG("nds bootstrap", "release"));
        _values.push_back(LANG("nds bootstrap", "nightly"));
        _values.push_back(LANG("save type", "default"));
        nightlyItem = nextFirstTabItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "text"), _values,
                                  _romInfo.saveInfo().getNightly());

        _values.clear();
        _values.push_back(LANG("switches", "Disable"));
        _values.push_back(LANG("switches", "Enable"));
        _values.push_back(LANG("save type", "default"));
        dsmodeItem = nextFirstTabItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "dsmode"), _values,
                                  _romInfo.saveInfo().getDsMode());

        _values.clear();
        _values.push_back(LANG("switches", "Disable"));
        _values.push_back(LANG("switches", "Enable"));
        _values.push_back(LANG("save type", "default"));
        boostcpuItem = nextFirstTabItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "boostcpu"), _values,
                                  _romInfo.saveInfo().getBoostCpu());

        _values.clear();
        _values.push_back(LANG("switches", "Disable"));
        _values.push_back(LANG("switches", "Enable"));
        _values.push_back(LANG("save type", "default"));
        cardreaddmaItem = nextFirstTabItem++;
        settingWnd.addSettingItem(LANG("nds bootstrap", "carddma"), _values,
                                  _romInfo.saveInfo().getCardReadDma());

        _values.clear();
        _values.push_back(LANG("switches", "Auto"));
        _values.push_back(LANG("switches", "Disable"));
        _values.push_back(LANG("async card read", "Minimal"));
        _values.push_back(LANG("async card read", "Full"));
        asyncCardReadItem = nextFirstTabItem++;
        settingWnd.addSettingItem(LANG("async card read", "Async Card Read"), _values,
                                  _romInfo.saveInfo().getAsyncCardRead());
    }

    size_t dsiWareBooterItem = (size_t)-1;
    if (_romInfo.isDSiWare() && _fullName.compare(0, 4, "sd:/") == 0) {
        _values.clear();
        _values.push_back(lang().GetString("nds bootstrap", "Global", "Global"));
        _values.push_back(lang().GetString("nds bootstrap", "nds-bootstrap", "nds-bootstrap"));
        _values.push_back(lang().GetString("nds bootstrap", "Unlaunch", "Unlaunch"));
        dsiWareBooterItem = nextFirstTabItem++;
        settingWnd.addSettingItem(
                lang().GetString("nds bootstrap", "dsiware booter", "DSiWare booter"),
                _values, _romInfo.saveInfo().getDsiWareBooter());
    }

    settingWnd.addSettingTab(LANG("save type", "tab2"));

    _values.clear();
    _values.push_back(LANG("switches", "Disable"));
    _values.push_back(LANG("switches", "Enable"));
    _values.push_back(formatString(LANG("switches", "Global").c_str(),
                                   gs().cheats ? LANG("switches", "Enable").c_str()
                                               : LANG("switches", "Disable").c_str()));
    settingWnd.addSettingItem(LANG("patches", "cheating system"), _values,
                              _romInfo.saveInfo().getCheat());

    settingWnd.addSettingItem(LANG("save type", "save slot"), saveSlotLabels(),
                              _romInfo.saveInfo().getSlot());

    _values.clear();
    _values.push_back(LANG("icon", "transparent"));
    _values.push_back(LANG("icon", "as is"));
    _values.push_back(LANG("icon", "firmware"));
    settingWnd.addSettingItem(LANG("icon", "icon"), _values, _romInfo.saveInfo().getIcon());

    if (!_romInfo.isDSiWare()) {
        settingWnd.addSettingButton(LANG("saveslot", "title"),
                                    lang().GetString("saveslot", "copy", "Copy"))
                ->clicked.connect(this, &cRomInfoWnd::copySaveSlot);
    }

    // Refactor this to support nds-bs override in the future
    //_values.clear();
    //_values.push_back(LANG("save type", "default"));
    //_values.push_back(LANG("language", "ja"));
    //_values.push_back(LANG("language", "en"));
    //_values.push_back(LANG("language", "fr"));
    //_values.push_back(LANG("language", "de"));
    //_values.push_back(LANG("language", "it"));
    //_values.push_back(LANG("language", "es"));
    //settingWnd.addSettingItem(LANG("language", "text"), _values, _romInfo.saveInfo().getLanguage());

    _settingWnd = &settingWnd;

    u32 ret = settingWnd.doModal();
    _settingWnd = NULL;
    if (ID_CANCEL == ret) return;

    _romInfo.saveInfo().saveType = cSaveManager::DisplaySaveTypeToSaveType(
            (DISPLAY_SAVE_TYPE)settingWnd.getItemSelection(ITEM_SAVETYPE));

    const char* stLangStrings[] = {"Unknown", "No Save", "4K",      "64K", "512K", "2M",  "4M",
                                   "8M",      "Unknown", "Unknown", "1M",  "16M",  "32M", "64M"};
    if (_romInfo.saveInfo().saveType < sizeof(stLangStrings) / sizeof(char*)) {
        _saveTypeText = formatString(
                LANG("rom info", "save type").c_str(),
                LANG("save type", stLangStrings[_romInfo.saveInfo().saveType]).c_str());
        addCode();
    }

    u8 loader_choice = 2, nightly_choice = 2, dsmode_choice = 2, boostcpu_choice = 2, cardreaddma_choice = 2;
    if (loaderItem != (size_t)-1)
        loader_choice = settingWnd.getItemSelection(0, loaderItem);
    if (nightlyItem != (size_t)-1)
        nightly_choice = settingWnd.getItemSelection(0, nightlyItem);
    if (dsmodeItem != (size_t)-1)
        dsmode_choice = settingWnd.getItemSelection(0, dsmodeItem);
    if (boostcpuItem != (size_t)-1)
        boostcpu_choice = settingWnd.getItemSelection(0, boostcpuItem);
    if (cardreaddmaItem != (size_t)-1)
        cardreaddma_choice = settingWnd.getItemSelection(0, cardreaddmaItem);

    if (loader_choice == (u8)-1) loader_choice = RetailGlobal;
    if (!woodEligible && storedLoader == RetailWood && loader_choice == RetailGlobal)
        loader_choice = RetailWood;
    if (nightly_choice == (u8)-1) nightly_choice = 2;
    if (dsmode_choice == (u8)-1) dsmode_choice = 2;
    if (boostcpu_choice == (u8)-1) boostcpu_choice = 2;
    if (cardreaddma_choice == (u8)-1) cardreaddma_choice = 2;

    _romInfo.saveInfo().setFlags(
            0, 0, 0, settingWnd.getItemSelection(ITEM_CHEATS),
            settingWnd.getItemSelection(ITEM_SAVESLOT), 2, 0, 0, settingWnd.getItemSelection(ITEM_ICON), 0, 0,
            loader_choice, nightly_choice, dsmode_choice, boostcpu_choice, cardreaddma_choice);

    if (dsiWareBooterItem != (size_t)-1) {
        _romInfo.saveInfo().setDsiWareBooter(
                settingWnd.getItemSelection(0, dsiWareBooterItem));
    }
    if (asyncCardReadItem != (size_t)-1) {
        _romInfo.saveInfo().setAsyncCardRead(settingWnd.getItemSelection(0, asyncCardReadItem));
    }

    saveManager().updateCustomSaveList(_romInfo.saveInfo());
}

void cRomInfoWnd::pressFlash(void) {
    if (_romInfo.isGbaRom()) {
        CGbaLoader(_fullName).Load(true, true);
    }
}

void cRomInfoWnd::pressCopy(void) {
    if (_romInfo.isGbaRom() && CGbaLoader::CheckPSRAM(_size)) {
        CGbaLoader(_fullName).Load(false, true);
    }
}

void cRomInfoWnd::pressCheats(void) {
    if (!_romInfo.isDSRom() || _romInfo.isHomebrew()) return;
    showCheats(_fullName);
}

void cRomInfoWnd::showCheats(const std::string& aFileName) {
    u32 w = 256;
    u32 h = 179;
    cCheatWnd cheatWnd((256 - w) / 2, (192 - h) / 2, w, h, NULL, LANG("cheats", "title"));
    if (cheatWnd.parse(aFileName)) cheatWnd.doModal();
}

void cRomInfoWnd::addCode(void) {
    char gameCode[5];
    memcpy(gameCode, _romInfo.saveInfo().gameCode, sizeof(_romInfo.saveInfo().gameCode));
    gameCode[4] = 0;
    if (_saveTypeText.length()) _saveTypeText += ", ";
    _saveTypeText += formatString(LANG("rom info", "game code").c_str(), gameCode);
    if (_romInfo.version() > 0) {
        _saveTypeText += formatString("v%02d", _romInfo.version());
    }
}

std::vector<std::string> cRomInfoWnd::saveSlotLabels() const {
    std::vector<std::string> labels;
    const std::string location = cSaveManager::saveLocation(_fullName);
    for (u8 slot = 0; slot < 4; ++slot) {
        std::string label = slot ? std::to_string(slot) : LANG("save type", "default");
        struct stat st;
        const std::string path = cSaveManager::generateSaveName(location, slot);
        if (stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode)) label += "*";
        labels.push_back(label);
    }
    return labels;
}

void cRomInfoWnd::copySaveSlot() {
    const std::string title = LANG("saveslot", "title");
    const std::vector<std::string> labels = saveSlotLabels();
    std::vector<std::string> sourceLabels;
    std::vector<u8> sourceSlots;
    size_t selectedSource = 0;
    const int activeSlot = gs().saveSlotOverride >= 0 ? gs().saveSlotOverride
                                                    : _settingWnd->getItemSelection(ITEM_SAVESLOT);
    for (u8 slot = 0; slot < labels.size(); ++slot) {
        if (labels[slot].back() != '*') continue;
        if (slot == activeSlot) selectedSource = sourceSlots.size();
        sourceSlots.push_back(slot);
        sourceLabels.push_back(labels[slot]);
    }
    if (sourceSlots.empty()) {
        messageBox(_settingWnd, title,
                   lang().GetString("saveslot", "no saves",
                                    "No saves found. Play and save first, or check Use Saves Folder."),
                   MB_OK);
        return;
    }

    const u8 initialSource = sourceSlots[selectedSource];
    u8 selectedTarget = (initialSource + 1) % 4;
    for (u8 slot = 0; slot < labels.size(); ++slot) {
        if (labels[slot].back() != '*') {
            selectedTarget = slot;
            break;
        }
    }
    for (;;) {
        cSettingWnd picker(0, 0, 252, 188, _settingWnd, title);
        picker.addSettingItem(lang().GetString("saveslot", "source slot", "Source Save Slot"),
                              sourceLabels, selectedSource);
        picker.addSettingItem(LANG("saveslot", "target slot"), labels, selectedTarget);
        picker.setConfirmMessage("");
        if (picker.doModal() != ID_OK) return;
        selectedSource = picker.getItemSelection(0, 0);
        selectedTarget = picker.getItemSelection(0, 1);
        const u8 source = sourceSlots[selectedSource];
        const u8 target = selectedTarget;
        if (source == target) {
            messageBox(_settingWnd, title,
                       lang().GetString("saveslot", "same slot", "Choose a different target slot."),
                       MB_OK);
            continue;
        }

        const std::string location = cSaveManager::saveLocation(_fullName);
        const std::string from = cSaveManager::generateSaveName(location, source);
        const std::string to = cSaveManager::generateSaveName(location, target);
        struct stat st;
        const bool exists = stat(to.c_str(), &st) == 0;
        if (exists && S_ISREG(st.st_mode)) {
            const std::string warning = lang().GetString(
                    "saveslot", "overwrite", "Replace the existing save in the target slot?");
            if (messageBox(_settingWnd, title, warning, MB_YES | MB_NO) != ID_YES) continue;
        }

        const std::string result = cSaveManager::copySaveFile(from, to, exists);
        messageBox(_settingWnd, title, result, MB_OK);
        _settingWnd->setItemTexts(ITEM_SAVESLOT, saveSlotLabels());
        return;
    }
}
