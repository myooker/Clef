#include <crow/app.h>
#include <crow/routing.h>

#include "clef.h"
#include "utils.h"
#include "format_handlers/factory.h"

namespace clef::routes {
    namespace {
        auto previewImage(std::string_view path) {
            std::ifstream file { path.data(), std::ios::binary };
            const auto mimeType = clef::utils::fileExtensionToType<utils::AsMimeType>(path);
            std::ostringstream buff;
            buff << file.rdbuf();
            CROW_LOG_DEBUG << utils::getFunctionName() << "mimeType: " << mimeType;
            crow::response res;
            res.set_header("Content-Type", mimeType);
            res.body = std::move(buff).str();

            return res;
        }

        auto previewTags(std::string_view path) {
            using namespace music::handler;
            const std::string fileExtension = fs::path(path).extension().string();
            CROW_LOG_WARNING << utils::getFunctionName() << "requested file: " << path;

            if (!fs::is_regular_file(path)) {
                CROW_LOG_ERROR << utils::getFunctionName() << http::messages::fileNotFound;
                return crow::response { 404, http::messages::fileNotFound.data() };
            }
            const auto handler = Factory::create(fileExtension);
            if (!handler) {
                CROW_LOG_ERROR << utils::getFunctionName() << http::messages::unsupportedFileFormat;
                return crow::response { 422, http::messages::unsupportedFileFormat.data() };
            }
            const auto result = handler->listMusicTags(path.data());

            if (!result.has_value()) {
                CROW_LOG_ERROR << utils::getFunctionName() << "error occurred: " << result.error();
                return crow::response { 422, http::messages::invalidAudioFile.data() };
            }
            crow::response res(result.value().dump());
            res.set_header("Content-Type", "application/json");
            return res;
        }
    }
    void files(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/files").methods("GET"_method)
        ([&application](const crow::request &req) {
            const char *path = req.url_params.get("path");
            if (path) {
                if (!application.isMountPoint(path)) {
                    CROW_LOG_WARNING << utils::getFunctionName() << http::messages::pathForbidden;
                    return crow::response { 403, http::messages::pathForbidden.data() };
                }
                if (!fs::is_regular_file(path)) {
                    CROW_LOG_WARNING << utils::getFunctionName() << http::messages::fileNotFound;
                    return crow::response { 404, http::messages::fileNotFound.data() };
                }
                const auto type = utils::fileExtensionToType<utils::AsMimeType>(path);
                if (type.starts_with("image/")) { // that's going to backfire in the future, but I leave it because it works. for now
                    return previewImage(path);
                }
                return previewTags(path);
            }
            CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathRequired;
            return crow::response { 400, http::messages::pathRequired.data() };
        });
    }
}
