#include "oggFlac.h"

#include <crow/logging.h>
#include <oggflacfile.h>

#include "../tags/xiph.h"

using namespace clef::music::handler;
namespace xiph = clef::music::xiph;

std::expected<std::string, std::string> OggFlac::getArtist(std::string_view filepath) {
    TagLib::Ogg::FLAC::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->artist().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggFlac::getAlbum(std::string_view filepath) {
    TagLib::Ogg::FLAC::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->album().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggFlac::getTitle(std::string_view filepath) {
    TagLib::Ogg::FLAC::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->title().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<std::string, std::string> OggFlac::getGenre(std::string_view filepath) {
    TagLib::Ogg::FLAC::File file { filepath.data() };
    if (file.isValid())
        return file.tag()->genre().to8Bit(true);
    return std::unexpected(std::string(filepath) + "is not valid");
}

std::expected<json, std::string> OggFlac::listMusicTags(const std::string &filePath) {
    TagLib::Ogg::FLAC::File file{filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << filePath << " is not valid";
        return std::unexpected(filePath + " is not valid");
    }
    if (file.hasXiphComment()) {
        json j = json::object();
        const auto tag = file.tag();
        j["xiph"] = xiph::listMusicTags(tag);
        return j;
    }
    CROW_LOG_ERROR << "(" << __func__ << ") " << filePath << " does not have Xiph Comments";
    return std::unexpected(filePath + " does not have Xiph Comments");
}

crow::response OggFlac::removeMusicTag(TagChangeRequest &tagStruct, std::string *clefId) {
    using namespace clef::music;
    TagLib::Ogg::FLAC::File file{tagStruct.filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << __PRETTY_FUNCTION__ << ": " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }
    if (!file.hasXiphComment()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << tagStruct.filePath << " does not have Xiph Comments";
        return crow::response { 422, clef::http::messages::fileHasNoTags.data() };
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

crow::response OggFlac::addMusicTag(TagChangeRequest &tagStruct, std::string *clefId) {
    TagLib::Ogg::FLAC::File file{tagStruct.filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }
    if (!file.hasXiphComment()) {
        CROW_LOG_ERROR << "(" << __func__ << ") " << tagStruct.filePath << " does not have Xiph Comments";
        return crow::response { 422, clef::http::messages::fileHasNoTags.data() };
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

crow::response OggFlac::editMusicTags(TagChangeRequest &tagStruct, std::string *clefId) {
    using namespace clef::music;
    TagLib::Ogg::FLAC::File file{tagStruct.filePath.c_str()};

    if (!file.isValid()) {
        CROW_LOG_ERROR << "(OggFlac::" << __func__ << ".multi) " << tagStruct.filePath << " is not valid";
        return crow::response { 422, clef::http::messages::invalidAudioFile.data() };
    }
    if (!file.hasXiphComment()) {
        CROW_LOG_ERROR << "(OggFlac::" << __func__ << ".multi) " << tagStruct.filePath << " does not have Xiph Comments";
        return crow::response { 422, clef::http::messages::fileHasNoTags.data() };
    }

    auto *tag = file.tag();
    const auto result = xiph::editMusicTags(tag, tagStruct);
    if (!result)
        return crow::response { 422, result.error() };
    if (clefId) xiph::ensureClefId(tag, clefId);
    file.save();

    return crow::response { 200 };
}

std::expected<std::string, std::string> OggFlac::resolveTag(const std::string_view tag, std::string_view) {
    return clef::music::xiph::resolveTag(tag);
}
