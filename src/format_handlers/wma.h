#ifndef CLEF_WMA_H
#define CLEF_WMA_H

#include <asftag.h>
#include "interface.h"

namespace clef::music::handler {
    class Wma : public Interface {
    private:
        static void ensureClefId(TagLib::ASF::Tag *tag, std::string *clefid);
    public:
        std::expected<std::string, std::string> getArtist(std::string_view filepath) override;
        std::expected<std::string, std::string> getAlbum(std::string_view filepath) override;
        std::expected<std::string, std::string> getTitle(std::string_view filepath) override;
        std::expected<std::string, std::string> getGenre(std::string_view filepath) override;
        std::expected<json, std::string> listMusicTags(const std::string &filepath) override;
        std::optional<crow::response> removeMusicTag(TagChangeRequest& tagStruct, std::string* clefId) override;
        std::optional<crow::response> addMusicTag(TagChangeRequest& tagStruct, std::string* clefId) override;
        std::optional<crow::response> editMusicTags(TagChangeRequest& tagStruct, std::string* clefId) override;
    };
}

#endif //CLEF_WMA_H
