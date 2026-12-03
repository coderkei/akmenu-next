/*
    mainlist.cpp
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2007-2009 somebody
    Copyright (C) 2009 yellow wood goblin

    SPDX-License-Identifier: GPL-3.0-or-later
*/

//�

#include "mainlist.h"
#include <fat.h>
#include <sys/dir.h>
#include <sys/stat.h>
#include <time.h>
#include "../../share/memtool.h"
#include "dbgtool.h"
#include "favourites_banner_bin.h"
#include "folder_banner_bin.h"
#include "gba_banner_bin.h"
#include "inifile.h"
#include "iconassets.h"
#include "language.h"
#include "microsd_banner_bin.h"
#include "nand_banner_bin.h"
#include "nds_save_banner_bin.h"
#include "progresswnd.h"
#include "recents_banner_bin.h"
#include "startmenu.h"
#include "systemfilenames.h"
#include "timetool.h"
#include "unicode.h"
#include "unknown_banner_bin.h"
#include "windowmanager.h"
#include "fsmngr.h"
#include "pluginmngr.h"
#include "irqs.h"
#include "launcher/DsiMenuLauncher.h"
#include "launcher/Slot1Banner.h"

using namespace akui;

namespace {
bool loadBannerFromBin(DSRomInfo& rominfo, const std::string& path, bool sidecar) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) {
        return false;
    }

    // Keep the banner buffer off the ARM9 stack and avoid replacing a valid
    // fallback with a partial banner if a sidecar is truncated.
    static tNDSBanner loadedBanner;
    size_t read = fread(&loadedBanner, 1, sizeof(loadedBanner), f);
    fclose(f);
    if (read != sizeof(loadedBanner)) return false;

    memcpy(&rominfo.banner(), &loadedBanner, sizeof(loadedBanner));
    rominfo.setExtIcon("");
    rominfo.setBannerFile(path, sidecar);
    return true;
}

bool isNativeDSRom(const std::string& filename) {
    size_t lastDotPos = filename.find_last_of('.');
    if (filename.npos == lastDotPos) return false;

    std::string extName = filename.substr(lastDotPos);
    for (size_t ii = 0; ii < extName.size(); ++ii) extName[ii] = tolower(extName[ii]);
    return ".nds" == extName || ".ndz" == extName || ".dsi" == extName ||
           ".srl" == extName || ".ids" == extName;
}

std::string gameTitleFor(const std::string& filename) {
    DSRomInfo rominfo;
    bool hasBanner = false;
    if (isNativeDSRom(filename)) {
        rominfo.MayBeDSRom(filename);
        hasBanner = rominfo.isDSRom();
    } else {
        const cPluginManager::PluginAssociation* plugin = pluginManager().findPlugin(filename);
        if (plugin) hasBanner = loadBannerFromBin(rominfo, plugin->iconPath, false);
    }

    // A file-specific banner overrides both the ROM banner and plugin icon.
    if (loadBannerFromBin(rominfo, filename + ".bin", true)) hasBanner = true;

    if (!hasBanner) return "";
    return unicode_to_local_string(rominfo.banner().titles[gs().language], 128, NULL);
}
}  // namespace

cMainList::cMainList(s32 x, s32 y, u32 w, u32 h, cWindow* parent, const std::string& text)
    : cListView(x, y, w, h, parent, text),
      _showAllFiles(false),
      _topCount(6),
      _topuSD(0),
      _topuDSiSD(1),
      _topFavorites(2),
      _topRecent(3),
      _topSlot1(4),
      _topSlot2(5) {
    _viewMode = VM_LIST;
    _activeIconScale = 1;
    _activeIconToken = 0;
    _activeIcon.hide();
    _activeIcon.update();
    animationManager().addAnimation(&_activeIcon);
    dbg_printf("_activeIcon.init\n");

    if (!isDSiMode()) {
        _topCount = 4;
        _topuSD = 0;
        _topFavorites = 1;
        _topRecent = 2;
        _topSlot2 = 3;
        _topuDSiSD = 4;
        _topSlot1 = 5;
    } else {
        if (fsManager().isFlashcart()) {
            if (fsManager().isSDInserted()) {
                _topCount = 4;
                _topuSD = 0;
                _topuDSiSD = 1;
                _topFavorites = 2;
                _topRecent = 3;
                _topSlot2 = 4;
                _topSlot1 = 5;
            } else {
                _topCount = 3;
                _topuSD = 0;
                _topFavorites = 1;
                _topRecent = 2;
                _topSlot2 = 3;
                _topuDSiSD = 4;
                _topSlot1 = 5;
            }
        } else {
            _topCount = 4;
            _topuDSiSD = 0;
            _topFavorites = 1;
            _topRecent = 2;
            _topSlot1 = 3;
            _topuSD = 4;
            _topSlot2 = 5;
            _showDsiLauncher = hasDsiMenuLauncher();
            if (_showDsiLauncher) {
                ++_topCount;
                _topuSD = 5;
                _topSlot2 = 6;
            }
        }
    }
}

cMainList::~cMainList() {}

int cMainList::init() {
    CIniFile ini(SFN_UI_SETTINGS);
    _textColor = ini.GetInt("main list", "textColor", RGB15(7, 7, 7));
    _textColorHilight = ini.GetInt("main list", "textColorHilight", RGB15(31, 0, 31));
    _selectionBarColor1 = ini.GetInt("main list", "selectionBarColor1", RGB15(16, 20, 24));
    _selectionBarColor2 = ini.GetInt("main list", "selectionBarColor2", RGB15(20, 25, 0));
    _selectionBarOpacity = ini.GetInt("main list", "selectionBarOpacity", 100);

    // selectedRowClicked.connect(this,&cMainList::executeSelected);

    insertColumn(ICON_COLUMN, "icon", 0);
    insertColumn(SHOWNAME_COLUMN, "showName", 0);
    insertColumn(INTERNALNAME_COLUMN, "internalName", 0);
    insertColumn(REALNAME_COLUMN, "realName", 0);  // hidden column for contain real filename
    insertColumn(SAVETYPE_COLUMN, "saveType", 0);
    insertColumn(FILESIZE_COLUMN, "fileSize", 0);

    setViewMode((cMainList::VIEW_MODE)gs().viewMode);

    _activeIcon.hide();

    return 1;
}

// Don't think this is used anymore?
/*static bool itemSortComp(const cListView::itemVector& item1, const cListView::itemVector& item2) {
    const std::string& fn1 = item1[cMainList::SHOWNAME_COLUMN].text();
    const std::string& fn2 = item2[cMainList::SHOWNAME_COLUMN].text();
    if ("../" == fn1) return true;
    if ("../" == fn2) return false;
    if ('/' == fn1[fn1.size() - 1] && '/' == fn2[fn2.size() - 1]) return fn1 < fn2;
    if ('/' == fn1[fn1.size() - 1]) return true;
    if ('/' == fn2[fn2.size() - 1]) return false;

    return fn1 < fn2;
}*/

static bool extnameFilter(const std::vector<std::string>& extNames, std::string extName) {
    if (0 == extNames.size()) return true;

    for (size_t i = 0; i < extName.size(); ++i) extName[i] = tolower(extName[i]);

    for (size_t i = 0; i < extNames.size(); ++i) {
        if (extName == extNames[i]) {
            return true;
        }
    }
    return false;
}

bool cMainList::enterDir(const std::string& dirName) {
    if (memcmp(dirName.c_str(), "...", 3) == 0 || dirName.empty())  // select RPG or SD card
    {
        removeAllRows();
        _romInfoList.clear();
        for (size_t i = 0; i < _topCount; ++i) {
            std::vector<std::string> a_row;
            a_row.push_back("");  // make a space for icon
            DSRomInfo rominfo;
            if (_topuSD == i) {
                a_row.push_back(LANG("mainlist", "microsd card"));
                a_row.push_back("");
                a_row.push_back("fat:/");
                rominfo.setBannerFromIcon("microsd_banner.bin", "folder", microsd_banner_bin);
            } else if (_topuDSiSD == i) {
                a_row.push_back("DSi SD");
                a_row.push_back("");
                a_row.push_back("sd:/");
                rominfo.setBannerFromIcon("microsd_banner.bin", "folder", microsd_banner_bin);
            } else if (_topSlot1 == i) {
                a_row.push_back(LANG("mainlist", "slot1 card"));
                a_row.push_back("");
                a_row.push_back("slot1:/");
                rominfo.setBannerFromIcon("nand_banner.bin", "folder", nand_banner_bin);
            } else if (_showDsiLauncher && i == _topCount - 1) {
                a_row.push_back(lang().GetString("mainlist", "dsi launcher", "DSi Launcher"));
                a_row.push_back("");
                a_row.push_back("dsilauncher:");
                rominfo.setBannerFromIcon("microsd_banner.bin", "folder", microsd_banner_bin);
            } else if (_topSlot2 == i) {
                a_row.push_back(LANG("mainlist", "slot2 card"));
                a_row.push_back("");
                a_row.push_back("slot2:/");
                rominfo.setBannerFromIcon("gba_banner.bin", "folder", gba_banner_bin);
            } else if (_topFavorites == i) {
                a_row.push_back(LANG("mainlist", "favorites"));
                a_row.push_back("");
                a_row.push_back("favorites:/");
                rominfo.setBannerFromIcon("favourites_banner.bin", "", favourites_banner_bin);
            } else if (_topRecent == i) {
                a_row.push_back(LANG("mainlist", "recent"));
                a_row.push_back("");
                a_row.push_back("recent:/");
                rominfo.setBannerFromIcon("recents_banner.bin", "", recents_banner_bin);
            }
            insertRow(i, a_row);
            _romInfoList.push_back(rominfo);
        }
        _currentDir = "";
        if (_slot1HasBanner) applySlot1Banner(false);
        directoryChanged();
        return true;
    }

    if ("slot2:/" == dirName) {
        _currentDir = "";
        directoryChanged();
        return true;
    }

    if ("slot1:/" == dirName) {
        _currentDir = "";
        directoryChanged();
        return true;
    }

    bool favorites = ("favorites:/" == dirName);
    bool recent = ("recent:/" == dirName);
    const int sortMode = recent ? cGlobalSettings::ESortName : gs().fileSortMode;
    DIR* dir = NULL;
    struct dirent* entry;

    if (!favorites && !recent) {
        dir = opendir(dirName.c_str());

        if (dir == NULL) {
            if (fsManager().getFSRoot() == dirName) {
                std::string title = LANG("sd card error", "title");
                std::string sdError = LANG("sd card error", "text");
                messageBox(NULL, title, sdError, MB_OK);
            }
            dbg_printf("Unable to open directory<%s>.\n", dirName.c_str());
            return false;
        }
    }

    removeAllRows();
    _romInfoList.clear();

    std::vector<std::string> extNames;
    extNames.push_back(".nds");
    extNames.push_back(".ndz");
    extNames.push_back(".dsi");
    extNames.push_back(".srl");
    extNames.push_back(".ids");
    extNames.push_back(".argv");
    if (gs().showGbaRoms > 0) extNames.push_back(".gba");
    const std::vector<std::string>& pluginExtensions = pluginManager().extensions();
    extNames.insert(extNames.end(), pluginExtensions.begin(), pluginExtensions.end());
    if (gs().fileListType > 0) extNames.push_back(".sav");
    if (_showAllFiles || gs().fileListType > 1) extNames.clear();

    // insert 一堆文件, 两列，一列作为显示，一列作为真实文件名
    std::string extName;

    // list dir
    {
        // Collect directory entries into structs to avoid repeated
        // reallocation of DSRomInfo objects which would OOM on larger dirs
        struct DirEntry {
            std::string showName;
            std::string realName;
            std::string gameTitle;
            bool isDir;
            time_t lastModified;
        };
        std::vector<DirEntry> entries;
        entries.reserve(256);

        cwl();
        if (favorites || recent) {
            CIniFile ini(favorites ? SFN_FAVORITES : SFN_RECENT);

            std::vector<std::string> items;
            ini.GetStringVector("main", "list", items, '|');
            std::string showname = "", realname = "";
            for (size_t ii = 0; ii < items.size(); ++ii) {

                size_t pos = items[ii].rfind('/', items[ii].length() - 2);
                if (pos == items[ii].npos) {
                    showname = items[ii];  // show name
                } else {
                    showname = items[ii].substr(pos + 1, items[ii].npos);  // show name
                }
                realname = items[ii];  // real name

                // Skip missing files
                struct stat st;
                if (0 != stat(realname.c_str(), &st)) continue;

                bool isDir = (FAT_getAttr(realname.c_str()) & ATTR_DIRECTORY) ? true : false;

                DirEntry de;
                de.showName = showname;
                de.realName = realname;
                de.isDir = isDir;
                de.lastModified = (sortMode == cGlobalSettings::ESortDateAsc ||
                                   sortMode == cGlobalSettings::ESortDateDesc)
                                          ? st.st_mtime
                                          : 0;
                entries.push_back(de);

            }
        } else if (dir) {
            while ((entry = readdir(dir)) != NULL) {
                std::string lfn(entry->d_name);

                // Hide hidden files unless enabled in settings
                if (!gs().showHiddenFiles &&
                    (lfn[0] == '.' || (FAT_getAttr((dirName + lfn).c_str()) & ATTR_HIDDEN))) {
                    continue;
                }

                bool isDir = (entry->d_type == DT_DIR);
                if (isDir) {
                    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                        continue;
                } else {
                    size_t lastDotPos = lfn.find_last_of('.');
                    extName = (lfn.npos != lastDotPos) ? lfn.substr(lastDotPos) : "";
                    if (!extnameFilter(extNames, extName)) continue;
                }

                DirEntry de;
                de.showName = isDir ? (lfn + "/") : lfn;
                de.realName = isDir ? (dirName + lfn + "/") : (dirName + lfn);
                de.isDir = isDir;
                de.lastModified = 0;
                if (sortMode == cGlobalSettings::ESortDateAsc ||
                    sortMode == cGlobalSettings::ESortDateDesc) {
                    struct stat st;
                    if (0 == stat(de.realName.c_str(), &st)) de.lastModified = st.st_mtime;
                }
                entries.push_back(de);
            }
            closedir(dir);
        }

        if (!recent && sortMode == cGlobalSettings::ESortGameTitle) {
            for (size_t ii = 0; ii < entries.size(); ++ii) {
                if (!entries[ii].isDir) entries[ii].gameTitle = gameTitleFor(entries[ii].realName);
            }
        }

        if (!recent) {
            std::sort(entries.begin(), entries.end(),
            [sortMode](const DirEntry& a, const DirEntry& b) {
                if ("../" == a.showName || "../" == b.showName) {
                    if ("../" == a.showName && "../" == b.showName) return false;
                    return "../" == a.showName;
                }
                if (a.isDir != b.isDir) return a.isDir;

                if (a.isDir || sortMode == cGlobalSettings::ESortName)
                    return stringComp(a.showName, b.showName);

                if (sortMode == cGlobalSettings::ESortDateAsc && a.lastModified != b.lastModified)
                    return a.lastModified < b.lastModified;
                if (sortMode == cGlobalSettings::ESortDateDesc && a.lastModified != b.lastModified)
                    return a.lastModified > b.lastModified;

                if (sortMode == cGlobalSettings::ESortGameTitle) {
                    const std::string& titleA = a.gameTitle.empty() ? a.showName : a.gameTitle;
                    const std::string& titleB = b.gameTitle.empty() ? b.showName : b.gameTitle;
                    if (stringComp(titleA, titleB)) return true;
                    if (stringComp(titleB, titleA)) return false;
                }
                return stringComp(a.showName, b.showName);
            });
        }

        // Build rows and rominfos in one pre-allocated pass
        _romInfoList.reserve(entries.size());

        // Pre-cache folder banner to avoid repeated SD reads
        tNDSBanner cachedFolderBanner;
        if (!loadIconAsset("folder_banner.bin", &cachedFolderBanner,
                           sizeof(cachedFolderBanner))) {
            memcpy(&cachedFolderBanner, folder_banner_bin, sizeof(cachedFolderBanner));
        }

        for (size_t ii = 0; ii < entries.size(); ++ii) {
            const DirEntry& de = entries[ii];

            std::vector<std::string> a_row;
            a_row.push_back("");            // icon
            a_row.push_back(de.showName);   // show name
            a_row.push_back("");            // internal name
            a_row.push_back(de.realName);   // real name
            insertRow(ii, a_row);

            DSRomInfo rominfo;
            const std::string& filename = de.realName;

            if (de.isDir) {
                rominfo.setBanner("folder", (const u8*)&cachedFolderBanner);
            } else {
                size_t lastDotPos = filename.find_last_of('.');
                extName = (filename.npos != lastDotPos) ? filename.substr(lastDotPos) : "";
                for (size_t jj = 0; jj < extName.size(); ++jj) extName[jj] = tolower(extName[jj]);

                bool allowExt = true, allowUnknown = false;
                if (".sav" == extName) {
                    rominfo.setBannerFromIcon("nds_save_banner.bin", "", nds_save_banner_bin);
                } else if (".gba" == extName) {
                    rominfo.MayBeGbaRom(filename);
                } else if (".argv" == extName) {
                    rominfo.setBannerFromIcon("unknown_banner.bin", "", unknown_banner_bin);
                } else if (".nds" != extName && ".ndz" != extName && ".dsi" != extName &&
                           ".srl" != extName && ".ids" != extName) {
                    const cPluginManager::PluginAssociation* plugin = pluginManager().findPlugin(filename);
                    if (plugin && loadBannerFromBin(rominfo, plugin->iconPath, false)) {
                        allowExt = false;
                    } else {
                        rominfo.setBannerFromIcon("unknown_banner.bin", "", unknown_banner_bin);
                        allowUnknown = true;
                    }
                } else {
                    rominfo.MayBeDSRom(filename);
                    allowExt = false;
                }
                if (allowExt) {
                    rominfo.setExtIcon(de.showName);
                    if (extName.length() && !rominfo.isExtIcon())
                        rominfo.setExtIcon(extName.substr(1));
                }
                if (allowUnknown && !rominfo.isExtIcon()) rominfo.setExtIcon("unknown");

                // Sidecars use the full filename, e.g. Mario.nds.bin.
                loadBannerFromBin(rominfo, filename + ".bin", true);
            }
            _romInfoList.push_back(rominfo);
        }
        _currentDir = dirName;
    }

    directoryChanged();

    return true;
}

void cMainList::updateSlot1Banner() {
    if (!fsManager().isDsiSdMode() || !(REG_SCFG_EXT & SCFG_EXT_SCFG_MBK_REG)) return;

    const bool present = !(REG_SCFG_MC & SCFG_MC_EJECTED);
    const u32 frame = cIRQ::vblankCount();
    if (present != _slot1Present) {
        _slot1Present = present;
        _slot1InsertedAt = frame;
        _slot1Attempts = 0;
        _slot1BannerChecked = false;
        if (_slot1HasBanner) {
            _slot1HasBanner = false;
            applySlot1Banner(true);
        }
        return;
    }
    if (!present || _slot1BannerChecked || frame - _slot1InsertedAt < 8 ||
        !_currentDir.empty() || _topSlot1 >= _rows.size()) return;

    u16 bannerTitle[128];
    if (!readSlot1Banner(_slot1Banner, bannerTitle, gs().language)) {
        _slot1BannerChecked = ++_slot1Attempts >= 3;
        _slot1InsertedAt = cIRQ::vblankCount();
        return;
    }
    _slot1BannerChecked = true;
    _slot1HasBanner = true;
    _slot1Title = unicode_to_local_string(bannerTitle, 128, nullptr);
    applySlot1Banner(true);
}

void cMainList::applySlot1Banner(bool notify) {
    if (!_currentDir.empty() || _topSlot1 >= _rows.size()) return;

    DSRomInfo& info = _romInfoList[_topSlot1];
    std::string name = LANG("mainlist", "slot1 card");
    std::string title;
    if (_slot1HasBanner) {
        info.setBanner("", reinterpret_cast<const u8*>(&_slot1Banner));
        title = _slot1Title;
        if (!title.empty()) {
            name = title;
            if (VM_LIST == _viewMode || VM_LIST_ICON == _viewMode) {
                for (char& ch : name) {
                    if (ch == '\n' || ch == '\r') ch = ' ';
                }
            }
        }
    } else {
        info.setBannerFromIcon("nand_banner.bin", "folder", nand_banner_bin);
    }

    _rows[_topSlot1][SHOWNAME_COLUMN].setText(name);
    _rows[_topSlot1][INTERNALNAME_COLUMN].setText(title.empty() ? name : title);
    if (notify && _selectedRowId == _topSlot1) {
        _activeIcon.hide();
        selectChanged(_selectedRowId);
    }
}

std::string cMainList::getSelectedFullPath() {
    if (!_rows.size()) return std::string("");
    return _rows[_selectedRowId][REALNAME_COLUMN].text();
}

std::string cMainList::getSelectedShowName() {
    if (!_rows.size()) return std::string("");
    return _rows[_selectedRowId][SHOWNAME_COLUMN].text();
}

bool cMainList::getRomInfo(u32 rowIndex, DSRomInfo& info) const {
    if (rowIndex < _romInfoList.size()) {
        info = _romInfoList[rowIndex];
        return true;
    } else {
        return false;
    }
}

void cMainList::setRomInfo(u32 rowIndex, const DSRomInfo& info) {
    if (!_romInfoList[rowIndex].isDSRom()) return;

    if (rowIndex < _romInfoList.size()) {
        _romInfoList[rowIndex] = info;
    }
}

void cMainList::selectRom(const std::string& romPath){
    for(unsigned int row = 0; row < _rows.size(); row++){
        if(romPath == _rows[row][REALNAME_COLUMN].text()){
            selectRow(row);
            break;
        }
    }
}

void cMainList::onSelectChanged(u32 index) {
    dbg_printf("%s\n", _rows[index][3].text().c_str());
}

void cMainList::onSelectedRowClicked(u32 index) {
    const INPUT& input = getInput();
    // dbg_printf("%d %d", input.touchPt.px, _position.x );
    if (input.touchPt.px > _position.x && input.touchPt.px < _position.x + 32)
        selectedRowHeadClicked(index);
}

void cMainList::onScrolled(u32 index) {
    _activeIconScale = 1;
    // updateActiveIcon( CONTENT );
}

void cMainList::backParentDir() {
    if ("..." == _currentDir) return;

    bool fat1 = (fsManager().getFSRoot() == _currentDir), favorites = ("favorites:/" == _currentDir), recent = ("recent:/" == _currentDir);
    if ("fat:/" == _currentDir || "sd:/" == _currentDir || fat1 || favorites || recent ||
        "/" == _currentDir) {
        enterDir("...");
        if (fat1) selectRow(_topuSD);
        if (favorites) selectRow(_topFavorites);
        if (recent) selectRow(_topRecent);
        return;
    }

    size_t pos = _currentDir.rfind("/", _currentDir.size() - 2);
    std::string parentDir = _currentDir.substr(0, pos + 1);
    dbg_printf("%s->%s\n", _currentDir.c_str(), parentDir.c_str());

    std::string oldCurrentDir = _currentDir;

    if (enterDir(parentDir)) {  // select last entered director
        for (size_t i = 0; i < _rows.size(); ++i) {
            if (parentDir + _rows[i][SHOWNAME_COLUMN].text() == oldCurrentDir) {
                selectRow(i);
            }
        }
    }
}

void cMainList::draw() {
    updateInternalNames();
    cListView::draw();
    updateActiveIcon(POSITION);
    drawIcons();
}

void cMainList::drawIcons()  // 直接画家算法画 icons
{
    if (VM_LIST != _viewMode){
        size_t total = _visibleRowCount;
        if (total > _rows.size() - _firstVisibleRowId) total = _rows.size() - _firstVisibleRowId;

        int icon_height = (VM_LIST_ICON == _viewMode) ? 16 : 32;
        bool small = (VM_LIST_ICON == _viewMode) ? true : false;

        for (size_t i = 0; i < total; ++i) {
            // 这里图像呈现比真正的 MAIN buffer 翻转要早，所以会闪一下
            // 解决方法是在 gdi().present 里边统一呈现翻转
            if (_firstVisibleRowId + i == _selectedRowId) {
                if (_activeIcon.visible()) {
                    continue;
                }
            }
            s32 itemX = _position.x + 1;
            s32 itemY = _position.y + i * _rowHeight + ((_rowHeight - icon_height) >> 1) - 1;
            _romInfoList[_firstVisibleRowId + i].drawDSRomIcon(itemX, itemY, _engine, small);
        }
    }
}

void cMainList::setViewMode(VIEW_MODE mode) {
    if (!_columns.size()) return;
    _viewMode = mode;
    switch (_viewMode) {
        case VM_LIST:
            _columns[ICON_COLUMN].width = 0;
            _columns[SHOWNAME_COLUMN].width = 250;
            _columns[INTERNALNAME_COLUMN].width = 0;
            arangeColumnsSize();
            setRowHeight(15);
            break;
        case VM_LIST_ICON:
            _columns[ICON_COLUMN].width = 21;
            _columns[SHOWNAME_COLUMN].width = 232;
            _columns[INTERNALNAME_COLUMN].width = 0;
            arangeColumnsSize();
            setRowHeight(18);
            break;
        case VM_ICON:
            _columns[ICON_COLUMN].width = 36;
            _columns[SHOWNAME_COLUMN].width = 214;
            _columns[INTERNALNAME_COLUMN].width = 0;
            arangeColumnsSize();
            setRowHeight(38);
            break;
        case VM_INTERNAL:
            _columns[ICON_COLUMN].width = 36;
            _columns[SHOWNAME_COLUMN].width = 0;
            _columns[INTERNALNAME_COLUMN].width = 214;
            arangeColumnsSize();
            setRowHeight(38);
            break;
    }
    if (_slot1HasBanner) applySlot1Banner(false);
    scrollTo(_selectedRowId - _visibleRowCount + 1);
}

void cMainList::updateActiveIcon(bool updateContent) {
    const INPUT& temp = getInput();
    bool allowAnimation = true;
    animateIcons(allowAnimation);

    // do not show active icon when hold key to list files. Otherwise the icon will not show
    // correctly.
    if (getInputIdleMs() > 1000 && VM_LIST != _viewMode && VM_LIST_ICON != _viewMode && allowAnimation &&
        _romInfoList.size() && 0 == temp.keysHeld && gs().Animation) {
        if (!_activeIcon.visible()) {
            u8 backBuffer[32 * 32 * 2];
            zeroMemory(backBuffer, 32 * 32 * 2);
            _activeIconToken = _romInfoList[_selectedRowId].iconToken();
            _romInfoList[_selectedRowId].drawDSRomIconMem(backBuffer);
            memcpy(_activeIcon.buffer(), backBuffer, 32 * 32 * 2);
            _activeIcon.setBufferChanged();

            s32 itemX = _position.x;
            s32 itemY = _position.y + (_selectedRowId - _firstVisibleRowId) * _rowHeight +
                        ((_rowHeight - 32) >> 1) - 1;
            _activeIcon.setPosition(itemX, itemY);
            _activeIcon.show();
            dbg_printf("sel %d ac ico x %d y %d\n", _selectedRowId, itemX, itemY);
            for (u8 i = 0; i < 8; ++i) dbg_printf("%02x", backBuffer[i]);
            dbg_printf("\n");
        } else if (_romInfoList[_selectedRowId].iconToken() != _activeIconToken) {
            // DSi animated icon moved to another frame
            u8 backBuffer[32 * 32 * 2];
            zeroMemory(backBuffer, 32 * 32 * 2);
            _activeIconToken = _romInfoList[_selectedRowId].iconToken();
            _romInfoList[_selectedRowId].drawDSRomIconMem(backBuffer);
            memcpy(_activeIcon.buffer(), backBuffer, 32 * 32 * 2);
            _activeIcon.setBufferChanged();
        }
    } else if (_activeIcon.visible()) {
        _activeIcon.hide();
        cwl();
    }
}

std::string cMainList::getCurrentDir() {
    return _currentDir;
}

void cMainList::updateInternalNames(void) {
    if (_viewMode == VM_INTERNAL) {
        size_t total = _visibleRowCount;
        if (total > _rows.size() - _firstVisibleRowId) total = _rows.size() - _firstVisibleRowId;
        for (size_t ii = 0; ii < total; ++ii) {
            const size_t row = _firstVisibleRowId + ii;
            if (_rows[row][INTERNALNAME_COLUMN].text().empty()) {
                DSRomInfo& rominfo = _romInfoList[row];
                std::string title;
                if (rominfo.hasSidecarBanner() || rominfo.isDSRom()) {
                    title = unicode_to_local_string(rominfo.banner().titles[gs().language], 128, NULL);
                }
                _rows[row][INTERNALNAME_COLUMN].setText(
                        title.empty() ? _rows[row][SHOWNAME_COLUMN].text() : title);
            }
        }
    }
}

bool cMainList::IsFavorites(void) {
    return ("favorites:/" == _currentDir);
}

bool cMainList::IsRecent(void) {
    return ("recent:/" == _currentDir);
}

void cMainList::SwitchShowAllFiles(void) {
    _showAllFiles = !_showAllFiles;
    enterDir(getCurrentDir());
}




