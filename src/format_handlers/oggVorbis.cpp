#include "oggVorbis.h"

#include <crow/logging.h>
#include <vorbisfile.h>

#include "../tags/xiph.h"

using namespace clef::music::handler;
namespace xiph = clef::music::xiph;

std::expected<std::string, std::string> OggVorbis::getArtist(std::string_view filepath) {
    TagLib::Vorbis::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->artist().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggVorbis::getAlbum(std::string_view filepath) {
    TagLib::Vorbis::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->album().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggVorbis::getTitle(std::string_view filepath) {
    TagLib::Vorbis::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->title().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggVorbis::getGenre(std::string_view filepath) {
    TagLib::Vorbis::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->genre().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<json, std::string> OggVorbis::listMusicTags(const std::string &filePath) {
    TagLib::Vorbis::File file{filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << filePath << " is not valid";
        return std::unexpected(filePath + " is not valid");
    }

    json j = json::object();
    j["xiph"] = xiph::listMusicTags(file.tag());
    return j;
}

crow::response OggVorbis::removeMusicTag(TagChangeRequest &tagStruct, std::string *clefId) {
    TagLib::Ogg::Vorbis::File file{tagStruct.filePath.c_str()};
    if (!file.isValid()) {
        CROW_LOG_ERROR << __PRETTY_FUNCTION__ << ": " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }

    auto *tag = file.tag();
    const auto result = xiph::removeMusicTag(tag, tagStruct);
    if (!result) {
        return crow::response { 422, result.error() };
    }
    if (clefId) xiph::ensureClefId(tag, clefId);
    file.save();
    CROW_LOG_INFO << __PRETTY_FUNCTION__ << ": " << tagStruct.filePath << " saved!";
    return crow::response { 200 };
}

crow::response OggVorbis::addMusicTag(TagChangeRequest &tagStruct, std::string *clefId) {
    TagLib::Ogg::Vorbis::File file{tagStruct.filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }

    auto resolve = resolveTag(tagStruct.fieldType, tagStruct.formatType);
    if (!resolve.has_value()) {
        CROW_LOG_ERROR << resolve.error();
        return crow::response { 422, clef::http::messages::unsupportedTag.data() };
    }
    auto *tag = file.tag();
    xiph::addMusicTag(tag, tagStruct, resolve.value());
    if (clefId) xiph::ensureClefId(tag, clefId);
    file.save();
    CROW_LOG_INFO << "(" << __func__ << ") " << tagStruct.filePath << " saved!";
    return crow::response { 200 };
}

crow::response OggVorbis::editMusicTags(TagChangeRequest &tagStruct, std::string *clefId) {
    using namespace clef::music;
    TagLib::Ogg::Vorbis::File file{tagStruct.filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(OggVorbis::" << __func__ << ".multi) " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }

    auto *tag = file.tag();
    const auto result = xiph::editMusicTags(tag, tagStruct);
    if (!result) {
        return crow::response { 422, result.error() };
    }
    if (clefId) xiph::ensureClefId(tag, clefId);
    file.save();
    CROW_LOG_INFO << "(OggVorbis::" << __func__ << ".multi) " << tagStruct.filePath << " saved!\n";

    return crow::response { 200 };
}

std::expected<std::string, std::string> OggVorbis::resolveTag(const std::string_view tag, std::string_view) {
    return xiph::resolveTag(tag);
}
