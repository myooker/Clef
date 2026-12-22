#include <crow/app.h>
#include <crow/routing.h>

#include "clef.h"
#include "utils.h"
#include "format_handlers/factory.h"

namespace clef::routes {
    using namespace nlohmann;
    void search(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/search").methods("GET"_method)
        ([&application](const crow::request &req) {
            using namespace clef::storage;
            const char *query = req.url_params.get("q");
            if (query) {
                CROW_LOG_INFO << utils::getFunctionName() << "searching for '" << query << "'";
                crow::response res;
                res.set_header("Content-Type", "application/json");
                res.body = application.getLibrary().search(query).dump();
                return res;
            }
            CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathRequired;
            return crow::response { 400, http::messages::pathRequired.data() };
        });
    }

    void undo(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/undo").methods("POST"_method)
        ([&application](const crow::request &req) {
            using namespace TagLib;
            using namespace music::handler;

            json j = json::parse(req.body, nullptr, false);
            if (j.is_discarded() || !j.is_object()) {
                return crow::response { 400, http::messages::invalidJson.data() };
            }

            const int id                { j.value("id", -1) }; // add enum NOT_FOUND instead of -1
            const std::string clefId    { j.value("clef_id", jsonMissingValue) };
            const std::string path      { j.value("path", jsonMissingValue) };

            const auto &historyDB = application.getTagHistoryDB();
            const auto target = historyDB.getUndoTarget(id, clefId, path);
            if (!target) {
                return crow::response { 404, http::messages::historyEntryNotFound.data() };
            }

            auto undoQuery = historyDB.getUndoHistory(*target);
            auto handler = Factory::create(utils::getExtension(path));
            if (!handler) {
                return crow::response { 422, http::messages::unsupportedFileFormat.data() };
            }

            bool isGood { true };
            while (isGood && undoQuery.executeStep()) {
                String action     { undoQuery.getColumn(0).getString(), String::UTF8 };
                String oldValue   { undoQuery.getColumn(1).getString(), String::UTF8 };
                String newValue   { undoQuery.getColumn(2).getString(), String::UTF8 };

                TagChangeRequest tagStruct {
                    .filePath = path,
                    .fieldType = target->tag,
                    .formatType = target->format
                };
                if (action == "add") {
                    tagStruct.value = newValue;
                    // Handler returns nullopt on success; a value means an error response.
                    if (auto resp = handler->removeMusicTag(tagStruct)) {
                        CROW_LOG_ERROR << utils::getFunctionName() << resp->body;
                        isGood = false;
                        break;
                    }
                } else if (action == "change") {
                    tagStruct.replaceWhat = newValue;
                    tagStruct.replaceWith = oldValue;
                    if (auto resp = handler->editMusicTags(tagStruct)) {
                        CROW_LOG_ERROR << utils::getFunctionName() << resp->body;
                        isGood = false;
                        break;
                    }
                } else if (action == "remove") {
                    tagStruct.value = oldValue;
                    if (auto resp = handler->addMusicTag(tagStruct)) {
                        CROW_LOG_ERROR << utils::getFunctionName() << resp->body;
                        isGood = false;
                        break;
                    }
                } else {
                    isGood = false;
                }
            }

            if (!isGood) {
                return crow::response { 500, http::messages::internalError.data() };
            }

            historyDB.deleteUndoHistory(*target);
            return crow::response { 200 };
        });
    }
}
