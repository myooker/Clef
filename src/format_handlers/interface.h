#ifndef CLEF_INTERFACE_H
#define CLEF_INTERFACE_H

#include <expected>
#include <optional>
#include <fileref.h>
#include <string>
#include <optional>
#include <string_view>

#include <crow/http_response.h>
#include <nlohmann/json.hpp>

#include "../../include/picture.h"
#include "../../include/tagChangeRequest.h"
#include "../../include/tagMapping.h"

using json = nlohmann::json;

namespace clef::music::handler {
    class Interface {
    public:
        virtual ~Interface() = default;

        virtual std::expected<std::string, std::string> getArtist(std::string_view filepath) = 0;
        virtual std::expected<std::string, std::string> getAlbum(std::string_view filepath) = 0;
        virtual std::expected<std::string, std::string> getTitle(std::string_view filepath) = 0;
        virtual std::expected<std::string, std::string> getGenre(std::string_view filepath) = 0;
        virtual std::expected<json, std::string> listMusicTags(const std::string &filePath) = 0;
        virtual std::optional<crow::response> removeMusicTag(TagChangeRequest &tagStruct, std::string *clefId = nullptr) = 0;
        virtual std::optional<crow::response> addMusicTag(TagChangeRequest &tagStruct, std::string *clefId = nullptr) = 0;
        virtual std::optional<crow::response> editMusicTags(TagChangeRequest &tagStruct, std::string *clefId = nullptr) = 0;
        static std::expected<tag::Picture, crow::response> getAlbumCover(std::string_view filePath);
        static std::optional<crow::response> removeAlbumCover(std::string_view filePath);
        static std::optional<crow::response> setAlbumCover(std::string_view filePath, std::string_view body, std::string_view mimeType);
        static std::expected<std::string, std::string> resolveTag(const std::string_view tag, const std::string_view formatType);
    };

    inline std::expected<tag::Picture, crow::response> Interface::getAlbumCover(std::string_view filePath) {
        using namespace clef::music;
        TagLib::FileRef file { filePath.data() };
        if (!file.isNull()) {
            if (const auto picturesProperty = file.complexProperties("PICTURE"); !picturesProperty.isEmpty()) {
                const auto frontPicture = picturesProperty.front();
                const auto bytes = frontPicture.value("data").toByteVector();
                tag::Picture pic {
                    .data = std::string(bytes.data(), bytes.size()),
                    .description = std::move(frontPicture.value("description").toString().to8Bit()),
                    .pictureType = std::move(frontPicture.value("pictureType").toString().to8Bit()),
                    .mimeType = std::move(frontPicture.value("mimeType").toString().to8Bit()),
                    .width = frontPicture.value("width").toInt(),
                    .height = frontPicture.value("height").toInt()
                };
                return pic;
            }
            CROW_LOG_ERROR << __PRETTY_FUNCTION__ << ": picture property is empty";
            return std::unexpected(crow::response{ 404, http::messages::coverNotFound.data() });
        }
        CROW_LOG_ERROR << __PRETTY_FUNCTION__ << ": " << filePath.data() << " is null";
        return std::unexpected(crow::response{ 422, http::messages::fileHasNoTags.data() });
    }

    inline std::optional<crow::response> Interface::removeAlbumCover(std::string_view filePath) {
        using namespace clef::music;
        TagLib::FileRef file { filePath.data() };
        if (!file.isNull()) {
            file.setComplexProperties("PICTURE", {});
            CROW_LOG_INFO << __PRETTY_FUNCTION__ << ": Removing picture from " << filePath.data();
            file.save();
            CROW_LOG_INFO << __PRETTY_FUNCTION__ << ": " << filePath.data() << " has been saved!";
            return {};
        }
        CROW_LOG_ERROR << __PRETTY_FUNCTION__ << ": " << filePath.data() << " is null";
        return crow::response { 422, http::messages::fileHasNoTags.data() };
    }

    inline std::optional<crow::response> Interface::setAlbumCover(std::string_view filePath, std::string_view body, std::string_view mimeType) {
        using namespace clef::music;
        TagLib::FileRef file { filePath.data() };
        if (!file.isNull()) {
            const TagLib::ByteVector data { body.data(), static_cast<unsigned int>(body.size()) };
            TagLib::VariantMap picture;
            picture.insert("data", data);
            picture.insert("mimeType", mimeType.data());
            picture.insert("pictureType", "Front Cover");

            TagLib::List<TagLib::VariantMap> pictures;
            pictures.append(picture);
            file.setComplexProperties("PICTURE", pictures);
            file.save();
            return {};
        }
        CROW_LOG_ERROR << __PRETTY_FUNCTION__ << ": " << filePath.data() << " is null";
        return crow::response { 422, http::messages::fileHasNoTags.data() };
    }


    inline std::expected<std::string, std::string> Interface::resolveTag(const std::string_view tag, const std::string_view formatType) {
        auto mappingFormat = formatType;
        if (formatType == "id3v24")
            mappingFormat = "id3v2";
        else if (formatType == "xiph")
            mappingFormat = "vorbis";
        return tag::getTagMap()->resolve(std::string(tag), std::string(mappingFormat));
    }

}

#endif // CLEF_INTERFACE_H
