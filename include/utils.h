#ifndef CLEF_UTILS_H
#define CLEF_UTILS_H

#include <concepts>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>

#include "directoryListing.h"

namespace clef::utils {
    struct AsMimeType { using type = std::string; };
    struct AsEntityType { using type = EntityType; };

    template<typename T>
        requires (std::same_as<T, AsMimeType> || std::same_as<T, AsEntityType>)
    T::type fileExtensionToType(const std::filesystem::path &path);

    bool naturalLess(std::string_view l, std::string_view r);
    bool nameLess(const FileEntity &a, const FileEntity &b);
    bool entityLess(const FileEntity &a, const FileEntity &b, const DirectoryListOptions &q);
    std::optional<bool> parseBool(std::string_view a);
    std::optional<DirectoryListOptions::SortType> parseSortType(std::string_view a);
    std::string generateId(std::size_t t=16);
    std::string getExtension(const std::string &path);
    std::string toUpperCase(std::string_view s);
    std::string getFunctionName(const std::source_location &location = std::source_location::current());
}

#endif // CLEF_UTILS_H
