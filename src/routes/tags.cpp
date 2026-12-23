#include <crow/app.h>
#include <crow/routing.h>

#include "clef.h"
#include "format_handlers/factory.h"
#include "routes/routes.h"
#include "tagConstants.h"
#include "utils.h"

namespace clef::routes {
    namespace {
        using music::handler::Interface;
        using TagLib::String;

        bool isClefId(std::string_view field) {
            using namespace music::tag;
            for (const auto prefix : { prefix::mp3, prefix::m4a }) {
                if (field.starts_with(prefix)) {
                    field.remove_prefix(prefix.size());
                    break;
                }
            }
            return String(std::string(field), String::UTF8).upper()
                == String(std::string(clefId), String::UTF8).upper();
        }

        crow::response addTag(Application &app, Interface &handler, TagChangeRequest &tag) {
            storage::id id {};
            if (app.getClefIdStatus()) id.clefId = utils::generateId();
            if (auto error = handler.addMusicTag(tag, app.getClefIdStatus() ? &id.clefId : nullptr))
                return std::move(*error);
            return app.getTagHistoryDB().insertAdd(tag, id);
        }

        crow::response editTag(Application &app, Interface &handler, TagChangeRequest &tag) {
            storage::id id {};
            if (app.getClefIdStatus()) id.clefId = utils::generateId();
            if (auto error = handler.editMusicTags(tag, app.getClefIdStatus() ? &id.clefId : nullptr))
                return std::move(*error);
            return app.getTagHistoryDB().insertEdit(tag, id);
        }

        crow::response removeTag(Application &app, Interface &handler, TagChangeRequest &tag) {
            storage::id id {};
            if (app.getClefIdStatus()) id.clefId = utils::generateId();
            if (auto error = handler.removeMusicTag(tag, app.getClefIdStatus() ? &id.clefId : nullptr))
                return std::move(*error);
            return app.getTagHistoryDB().insertRemove(tag, id);
        }
    }

    void tags(crow::Blueprint &bp, Application &application) {
        using HttpMethod = crow::HTTPMethod;
        using namespace nlohmann;
        using namespace music::handler;
        CROW_BP_ROUTE(bp, "/tags").methods("POST"_method, "PATCH"_method, "DELETE"_method)
        ([&application](const crow::request &req) {
            if (!req.body.empty()) {
                const auto body = json::parse(req.body, nullptr, false);

                if (!body.is_object()) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::invalidJson.data();
                    return crow::response { 400, http::messages::invalidJson.data() };
                }

                TagChangeRequest tagStruct {
                    .filePath = body.value("path", jsonMissingValue.data()),
                    .fieldType = body.value("tagType", jsonMissingValue.data()),
                    .formatType = body.value("format", jsonMissingValue.data()),
                    .replaceWhat = { body.value("replaceWhat", jsonMissingValue.data()), String::UTF8 },
                    .replaceWith = { body.value("replaceWith", jsonMissingValue.data()), String::UTF8 },
                    .value = { body.value("value", jsonMissingValue.data()), String::UTF8 }
                };

                if (!tagStruct.isValid(req.method)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::invalidRequestFields;
                    return crow::response { 400, http::messages::invalidRequestFields.data() };
                }
                if (!application.isMountPoint(tagStruct.filePath)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathForbidden;
                    return crow::response { 403, http::messages::pathForbidden.data() };
                }
                if (req.method == HttpMethod::DELETE && application.getClefIdStatus() && isClefId(tagStruct.fieldType)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::clefIdReadOnly;
                    return crow::response { 400, http::messages::clefIdReadOnly.data() };
                }

                const auto handler = Factory::create(utils::getExtension(tagStruct.filePath));
                if (!handler)
                    return crow::response { 422, http::messages::unsupportedFileFormat.data() };
                const auto resolved = handler->resolveTag(tagStruct.fieldType, tagStruct.formatType);
                if (!resolved)
                    return crow::response { 422, http::messages::unsupportedTag.data() };
                tagStruct.fieldType = *resolved;

                switch (req.method) {
                case HttpMethod::POST:
                    return addTag(application, *handler, tagStruct);
                case HttpMethod::PATCH:
                    return editTag(application, *handler, tagStruct);
                case HttpMethod::DELETE:
                    return removeTag(application, *handler, tagStruct);
                default:
                    return crow::response { 405 };
                }
            }
            return crow::response { 400, http::messages::bodyRequired.data() };
        });
    }

    void tagMapping(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/tagMap").methods("GET"_method)
        ([] {
            using namespace clef::music::tag;
            const auto map = getTagMap();
            if (!map) return crow::response { 500, http::messages::registryUnavailable.data() };
            crow::response res { map->aliases().dump() };
            res.set_header("Content-Type", "application/json");
            return res;
        });
    }
}
