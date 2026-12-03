// SPDX-License-Identifier: GPL-3.0-or-later
#include "ArgvShortcut.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <strings.h>
#include <utility>

namespace {
constexpr size_t maxBytes = 4096;
constexpr size_t maxArguments = 16;
constexpr size_t maxPath = 511;

size_t driveLength(const std::string& path) {
    if (strncasecmp(path.c_str(), "sd:/", 4) == 0) return 4;
    if (strncasecmp(path.c_str(), "fat:/", 5) == 0) return 5;
    return 0;
}

bool hasExtension(const std::string& path, const char* extension) {
    const auto dot = path.find_last_of('.');
    return dot != std::string::npos && strcasecmp(path.c_str() + dot, extension) == 0;
}

bool resolveTarget(const std::string& shortcut, std::string& target) {
    if (target.empty() || target.size() > maxPath || target.back() == '/') return false;
    const size_t drive = driveLength(target);
    const size_t shortcutDrive = driveLength(shortcut);
    if (drive == 0 && shortcutDrive == 0) return false;

    std::string path;
    if (drive != 0) {
        path = target;
    } else if (target.front() == '/') {
        path = shortcut.substr(0, shortcutDrive - 1) + target;
    } else {
        path = shortcut.substr(0, shortcut.find_last_of('/') + 1) + target;
    }

    const size_t rootLength = driveLength(path);
    std::string normalized = rootLength == 4 ? "sd:/" : "fat:/";
    std::string_view remaining(path.c_str() + rootLength);
    while (!remaining.empty()) {
        const auto slash = remaining.find('/');
        const auto part = remaining.substr(0, slash);
        if (part == "..") {
            if (normalized.size() == rootLength) return false;
            const auto lastSlash = normalized.find_last_of('/');
            normalized.resize(lastSlash < rootLength ? rootLength : lastSlash);
        } else if (!part.empty() && part != ".") {
            for (unsigned char byte : part) {
                if (byte < 32 || byte == ':' || byte == '\\') return false;
            }
            if (normalized.size() > rootLength) normalized += '/';
            normalized.append(part);
            if (normalized.size() > maxPath) return false;
        }
        if (slash == std::string_view::npos) break;
        remaining.remove_prefix(slash + 1);
    }

    if (!hasExtension(normalized, ".nds") && !hasExtension(normalized, ".dsi") &&
        !hasExtension(normalized, ".srl") && !hasExtension(normalized, ".ids") &&
        !hasExtension(normalized, ".app") && !hasExtension(normalized, ".ndz"))
        return false;
    target = std::move(normalized);
    return true;
}

bool parseArguments(std::string_view input, std::vector<std::string>& arguments) {
    if (input.substr(0, 3) == "\xEF\xBB\xBF") input.remove_prefix(3);
    std::string token;
    char quote = 0;
    bool started = false;
    const auto finish = [&]() {
        if (token.empty() || arguments.size() >= maxArguments) return false;
        arguments.push_back(std::move(token));
        token.clear();
        started = false;
        return true;
    };

    for (size_t i = 0; i < input.size(); ++i) {
        const char c = input[i];
        if (!quote && !started && (c == '#' || c == ';')) {
            while (i + 1 < input.size() && input[i + 1] != '\r' && input[i + 1] != '\n') ++i;
        } else if (!quote && std::isspace(static_cast<unsigned char>(c))) {
            if (started && !finish()) return false;
        } else if ((c == '"' || c == '\'') && (!quote || quote == c)) {
            quote = quote ? 0 : c;
            started = true;
        } else {
            if (quote && c == '\\' && i + 1 < input.size() &&
                (input[i + 1] == quote || input[i + 1] == '\\')) {
                token += input[++i];
            } else {
                token += c;
            }
            started = true;
        }
    }
    return !quote && (!started || finish()) && !arguments.empty();
}
}  // namespace

bool isArgvShortcut(const std::string& path) {
    return hasExtension(path, ".argv");
}

ArgvShortcutError readArgvShortcut(const std::string& path, std::vector<std::string>& arguments) {
    arguments.clear();
    FILE* file = fopen(path.c_str(), "rb");
    if (!file) return ArgvShortcutError::ReadFailed;
    // A bounded read avoids walking a long FAT cluster chain just to reject the file.
    std::string input(maxBytes + 1, '\0');
    const size_t length = fread(input.data(), 1, input.size(), file);
    const bool readOk = !ferror(file);
    if (fclose(file) != 0 || !readOk) return ArgvShortcutError::ReadFailed;
    if (length > maxBytes) return ArgvShortcutError::TooLarge;
    if (memchr(input.data(), 0, length)) return ArgvShortcutError::InvalidArguments;

    std::vector<std::string> parsed;
    if (!parseArguments(std::string_view(input.data(), length), parsed))
        return ArgvShortcutError::InvalidArguments;
    if (!resolveTarget(path, parsed.front())) return ArgvShortcutError::InvalidTarget;

    // Check the final payload after expanding argv[0] to an absolute path.
    size_t bytes = 0;
    for (const auto& argument : parsed) bytes += argument.size() + 1;
    if (bytes > maxBytes) return ArgvShortcutError::TooLarge;
    arguments = std::move(parsed);
    return ArgvShortcutError::None;
}
