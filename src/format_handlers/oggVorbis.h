#ifndef CLEF_OGGVORBIS_H
#define CLEF_OGGVORBIS_H

#include <expected>
#include <string>
#include <optional>
#include <string_view>

#include "interface.h"

namespace clef::music::handler {
    class OggVorbis : public Interface {
    public:
        std::expected<std::string, std::string> getArtist(std::string_view filepath) override;
        std::expected<std::string, std::string> getAlbum(std::string_view filepath) override;
        std::expected<std::string, std::string> getTitle(std::string_view filepath) override;
        std::expected<std::string, std::string> getGenre(std::string_view filepath) override;
        std::expected<json, std::string> listMusicTags(const std::string &filePath) override;
        std::optional<crow::response> removeMusicTag(TagChangeRequest &tagStruct, std::string *clefId = nullptr) override;
        std::optional<crow::response> addMusicTag(TagChangeRequest &tagStruct, std::string *clefId = nullptr) override;
        std::optional<crow::response> editMusicTags(TagChangeRequest &tagStruct, std::string *clefId = nullptr) override;
    };
} // audioFormat

#endif // CLEF_OGGVORBIS_H
