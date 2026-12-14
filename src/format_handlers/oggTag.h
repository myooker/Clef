#ifndef CLEF_OGGTAG_H
#define CLEF_OGGTAG_H

#include <expected>
#include <memory>
#include <string>
#include <optional>
#include <string_view>

#include "interface.h"

namespace clef::music::handler {
    class OggTag : public Interface {
    private:
        constexpr static std::string_view m_type { "vorbis" };
        std::string m_filePath{};
    public:
        std::expected<std::string, std::string> getArtist(std::string_view filepath) override;
        std::expected<std::string, std::string> getAlbum(std::string_view filepath) override;
        std::expected<std::string, std::string> getTitle(std::string_view filepath) override;
        std::expected<std::string, std::string> getGenre(std::string_view filepath) override;
        std::expected<json, std::string> listMusicTags(const std::string &filePath) override;
        std::optional<crow::response> removeMusicTag(TagChangeRequest &tagStruct, std::string *clefId = nullptr) override;
        std::optional<crow::response> addMusicTag(TagChangeRequest &tagStruct, std::string *clefId = nullptr) override;
        std::optional<crow::response> editMusicTags(TagChangeRequest &tagStruct, std::string *clefId = nullptr) override;
    private:
        std::unique_ptr<Interface> codecHandler(const std::string &filePath);
    };
} // audioFormat

#endif // CLEF_OGGTAG_H
