// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

enum class ArgvShortcutError { None, ReadFailed, TooLarge, InvalidArguments, InvalidTarget };

bool isArgvShortcut(const std::string& path);

// On success the first argument is the resolved executable path.
ArgvShortcutError readArgvShortcut(const std::string& path, std::vector<std::string>& arguments);
