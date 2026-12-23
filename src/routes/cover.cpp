#include <crow/app.h>
#include <crow/routing.h>
#include "clef.h"
#include "utils.h"
#include "format_handlers/factory.h"

namespace clef::routes {
    namespace {
        using namespace music::handler;
        auto getCover(std::string_view path) {
            const auto handler = Factory::create(utils::getExtension(path.data()));
            if (!handler) {
                CROW_LOG_ERROR << utils::getFunctionName() << http::messages::unsupportedFileFormat;
                return crow::response { 422, http::messages::unsupportedFileFormat.data() };
            }
            auto picture = handler->getAlbumCover(path);
            if (!picture) {
                CROW_LOG_ERROR << utils::getFunctionName() << picture.error().body;
                return std::move(picture.error());
            }
            crow::response response { std::move(picture->data) };
            response.set_header("Content-Type", std::move(picture->mimeType));
            return response;
        }

        auto deleteCover(std::string_view path) {
            const auto handler = Factory::create(utils::getExtension(path.data()));
            if (!handler) {
                CROW_LOG_ERROR << utils::getFunctionName();
                return crow::response { 422, http::messages::unsupportedFileFormat.data() };
            }
            if (auto picture = handler->removeAlbumCover(path)) {
                CROW_LOG_ERROR << utils::getFunctionName() << picture->body;
                return std::move(*picture);
            }
            return crow::response { 200 };
        }

        auto putCover(std::string_view path, const crow::request &req) {
            const auto handler = Factory::create(utils::getExtension(path.data()));
            if (!handler) {
                CROW_LOG_ERROR << utils::getFunctionName();
                return crow::response { 422, http::messages::unsupportedFileFormat.data() };
            }
            const auto &mimeType = req.get_header_value("Content-Type");
            const auto &data = req.body;
            CROW_LOG_DEBUG << utils::getFunctionName() << " Content-Type: " << mimeType;
            if (!mimeType.starts_with("image/")) {
                CROW_LOG_ERROR << utils::getFunctionName() << "Cover art must be an image";
                return crow::response { 415, "Expected an image MIME type" };
            }
            if (auto picture = handler->setAlbumCover(path, data, mimeType)) {
                CROW_LOG_ERROR << utils::getFunctionName() << picture->body;
                return std::move(*picture);
            }
            return crow::response { 200 };
        }
    }
    void cover(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/cover").methods("GET"_method, "DELETE"_method, "PUT"_method)
        ([&application](const crow::request &req) {
            using namespace clef;
            const char *path = req.url_params.get("path");
            if (path) {
                if (!application.isMountPoint(path)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathForbidden;
                    return crow::response { 403, http::messages::pathForbidden.data() };
                }
                switch (req.method) {
                case crow::HTTPMethod::GET:
                    return getCover(path);
                case crow::HTTPMethod::DELETE:
                    return deleteCover(path);
                case crow::HTTPMethod::PUT:
                    return putCover(path, req);
                default:
                    CROW_LOG_ERROR << utils::getFunctionName() << method_name(req.method) << " not allowed";
                    return crow::response { 405 };
                }
            }
            CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathRequired;
            return crow::response { 400, http::messages::pathRequired.data() };
        });
    }
}
