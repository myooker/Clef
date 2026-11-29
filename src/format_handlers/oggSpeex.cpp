#include "oggSpeex.h"

#include <crow/logging.h>
#include <speexfile.h>

#include "../tags/xiph.h"

using namespace clef::music::handler;
namespace xiph = clef::music::xiph;

std::expected<std::string, std::string> OggSpeex::getArtist(std::string_view filepath) {
    TagLib::Ogg::Speex::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->artist().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggSpeex::getAlbum(std::string_view filepath) {
    TagLib::Ogg::Speex::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->album().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggSpeex::getTitle(std::string_view filepath) {
    TagLib::Ogg::Speex::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->title().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggSpeex::getGenre(std::string_view filepath) {
    TagLib::Ogg::Speex::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->genre().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<json, std::string> OggSpeex::listMusicTags(const std::string &filePath) {
    TagLib::Ogg::Speex::File file{filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << filePath << " is not valid";
        return std::unexpected(filePath + " is not valid");
    }

    json j = json::object();
    j["xiph"] = xiph::listMusicTags(file.tag());
    return j;
}

crow::response OggSpeex::removeMusicTag(TagChangeRequest &tagStruct, std::string *clefId) {
    using namespace clef::music;
    TagLib::Ogg::Speex::File file{tagStruct.filePath.c_str()};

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

crow::response OggSpeex::addMusicTag(TagChangeRequest &tagStruct, std::string *clefId) {
    TagLib::Ogg::Speex::File file{tagStruct.filePath.c_str()};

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

crow::response OggSpeex::editMusicTags(TagChangeRequest &tagStruct, std::string *clefId) {
    TagLib::Ogg::Speex::File file{tagStruct.filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(OggSpeex::" << __func__ << ".multi) " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }

    auto *tag = file.tag();
    const auto result = xiph::editMusicTags(tag, tagStruct);
    if (!result) {
        return crow::response { 422, result.error() };
    }
    if (clefId) xiph::ensureClefId(tag, clefId);
    file.save();
    CROW_LOG_INFO << "(OggSpeex::" << __func__ << ".multi) " << tagStruct.filePath << " saved!\n";

    return crow::response { 200 };
}

std::expected<std::string, std::string> OggSpeex::resolveTag(std::string_view tag, std::string_view) {
    return clef::music::xiph::resolveTag(tag);
}
