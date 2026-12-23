#include <crow/app.h>
#include <crow/multipart_view.h>
#include <crow/routing.h>

#include "clef.h"
#include "directoryListing.h"
#include "utils.h"

namespace clef::routes {
    using namespace nlohmann;
    namespace {
        ordered_json buildDirectoryTree(const std::string &basePath, const DirectoryListOptions &query) {
            using namespace clef;

            std::vector<FileEntity> entities;
            const fs::path path { basePath };

            // Get size (number of entities) of inside a path and reserve it for vector
            {
                std::size_t count {};
                for (fs::directory_iterator it(path); it != fs::directory_iterator(); ++it)
                    count++;
                entities.reserve(count);
                CROW_LOG_DEBUG << __PRETTY_FUNCTION__ << "Reserved: " << count;
            }

            for (const auto &e : fs::directory_iterator(path)) {
                if (e.is_symlink()) continue;
                bool isDirectory { e.is_directory() };
                std::string filename { e.path().filename() };
                if (isDirectory) {
                    entities.push_back({
                        .name = std::move(filename), .type = EntityType::directory
                    });
                    continue;
                }
                const uintmax_t size = e.file_size();
                const auto type = utils::fileExtensionToType<utils::AsEntityType>(e.path());
                entities.push_back({
                    .name = std::move(filename), .ext = e.path().extension().string(), .size = size, .type = type
                });
            }

            std::ranges::sort(entities, [&query](const auto &a, const auto &b) {
                return utils::entityLess(a, b, query);
            });

            ordered_json j = json::object();

            const std::size_t esize = entities.size();
            const std::size_t begin = std::min(query.offset, esize);
            const std::size_t end = begin + std::min(
                query.limit == 0 ? esize - begin : query.limit, esize - begin);

            j["path"] = basePath;
            j["total"] = esize;
            j["offset"] = begin;
            j["limit"] = query.limit;
            j["entities"] = json::array();

            for (std::size_t o = begin; o < end; o++) {
                ordered_json t = json::object();
                t["name"] = std::move(entities[o].name);
                t["type"] = entities[o].typeString();
                t["extension"] = std::move(entities[o].ext);
                t["size"] = entities[o].size;
                j["entities"].push_back(std::move(t));
            }

            return j;
        }
    }

    void list(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/list").methods("GET"_method)
        ([&application](const crow::request &req) {
            using SortType = DirectoryListOptions::SortType;
            try {
                const char *path = req.url_params.get("path");
                const char *limit = req.url_params.get("limit");
                const char *offset = req.url_params.get("offset");
                const char *sort = req.url_params.get("sort");
                const char *asc = req.url_params.get("asc");

                if (!limit) limit = "0";
                if (!offset) offset = "0";

                auto sortType { SortType::name };
                if (sort) {
                    const auto p = utils::parseSortType(sort);
                    if (!p) return crow::response { 400, http::messages::unsupportedSort.data() };
                    sortType = *p;
                }

                bool ascending { true };
                if (asc) {
                    const auto p = utils::parseBool(asc);
                    if (!p) return crow::response { 400, http::messages::invalidAsc.data() };
                    ascending = *p;
                }

                if (path) {
                    if (!application.isMountPoint(path)) {
                        CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathForbidden;
                        return crow::response { 403, http::messages::pathForbidden.data() };
                    }
                    fs::path fpath;
                    {
                        std::string spath = path;
                        while (spath.ends_with('/'))
                            spath.pop_back();
                        fpath = std::move(spath);
                    }
                    if (fs::is_regular_file(fpath))
                        fpath = fpath.parent_path();
                    if (!fs::is_directory(fpath)) {
                        CROW_LOG_ERROR << utils::getFunctionName() << http::messages::directoryNotFound;
                        return crow::response { 404, http::messages::directoryNotFound.data() };
                    }
                    const DirectoryListOptions q {
                        .offset = static_cast<std::size_t>(std::max(0, std::stoi(offset))),
                        .limit = static_cast<std::size_t>(std::max(0, std::stoi(limit))),
                        .ascending = ascending,
                        .sort = sortType
                    };
                    crow::response res { buildDirectoryTree(fpath.string(), q).dump() };
                    res.set_header("Content-Type", "application/json");

                    return res;
                }
                if (!path) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathRequired;
                    return crow::response { 400, http::messages::pathRequired.data() };
                }
                return crow::response { 500, http::messages::internalError.data() };
            } catch (std::invalid_argument&) {
                CROW_LOG_ERROR << utils::getFunctionName() << "Requested limit or offset is not a number";
                return crow::response { 400, http::messages::invalidPagination.data() };
            } catch (std::out_of_range&) {
                CROW_LOG_ERROR << utils::getFunctionName() << "Requested limit or offset is out of range";
                return crow::response { 400, http::messages::paginationOutOfRange.data() };
            } catch (std::exception &e) {
                CROW_LOG_ERROR << utils::getFunctionName() << e.what();
                return crow::response { 500, http::messages::internalError.data() };
            }
        });
    }

    void rename(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/rename").methods("PATCH"_method)
        ([&application](const crow::request &req) {
		    if (!req.body.empty()) {
			    const ordered_json body = json::parse(req.body, nullptr, false);
			    if (body.is_discarded() || !body.is_object()) {
				    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::invalidJson;
				    return crow::response { 400, http::messages::invalidJson.data() };
			    }
			    const std::string_view path = body.value("path", clef::jsonMissingValue);
			    const std::string_view newName = body.value("newName", clef::jsonMissingValue);
			    if (!application.isJsonValid(path, newName)) {
				    CROW_LOG_ERROR << utils::getFunctionName() << "Fields 'path' and 'newName' must be non-empty strings.";
				    return crow::response { 400, http::messages::invalidRequestFields.data() };
			    }
			    if (!application.isMountPoint(path)) {
				    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathForbidden;
				    return crow::response { 403, http::messages::pathForbidden.data() };
			    }
			    const fs::path newDirictoryName { "/" / fs::path (path).parent_path() / fs::path(newName) };
			    const fs::path oldDirectoryName { path };
		        std::error_code ec;
			    if (!fs::exists(oldDirectoryName, ec)) {
				    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::fileNotFound;
				    return crow::response { 404, http::messages::fileNotFound.data() };
			    }
			    if (fs::exists(newDirictoryName, ec) && !fs::equivalent(oldDirectoryName, newDirictoryName, ec)) {
				    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::destinationExists;
				    return crow::response { 409, http::messages::destinationExists.data() };
			    }
			    fs::rename(oldDirectoryName, newDirictoryName, ec);
		        if (ec) {
		            CROW_LOG_ERROR << utils::getFunctionName() << ec.value() << ": " << ec.message();
		            return crow::response { 400, http::messages::renameFailed.data() };
		        }
			    CROW_LOG_WARNING << utils::getFunctionName() << oldDirectoryName << " has been renamed to " << newDirictoryName;
			    return crow::response { 200 };
		    }
		    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::bodyRequired;
            return crow::response{ 400, http::messages::bodyRequired.data() };
        });
    }

    void makeDirectory(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/directories").methods("POST"_method)
        ([&application](const crow::request &req) {
            if (!req.body.empty()) {
                const ordered_json body = json::parse(req.body, nullptr, false);
                if (body.is_discarded() || !body.is_object()) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::invalidJson;
                    return crow::response { 400, http::messages::invalidJson.data() };
                }
                const std::string_view path = body.value("path", clef::jsonMissingValue);
                const std::string_view name = body.value("name", clef::jsonMissingValue);
                if (!application.isJsonValid(path, name)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << "Fields 'path' and 'name' must be non-empty strings.";
                    return crow::response { 400, http::messages::invalidRequestFields.data() };
                }
                if (!application.isMountPoint(path)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::pathForbidden;
                    return crow::response { 403, http::messages::pathForbidden.data() };
                }
                const fs::path directoryName { fs::path(path) / fs::path(name) };
                if (fs::exists(directoryName)) {
                    CROW_LOG_ERROR << utils::getFunctionName() << http::messages::destinationExists;
                    return crow::response { 409, http::messages::destinationExists.data() };
                }
                std::error_code ec;
                fs::create_directory(directoryName, ec);
                if (ec) {
                    CROW_LOG_ERROR << ec.value() << ": " << ec.message();
                    return crow::response { 400, http::messages::createDirectoryFailed.data() };
                }
                CROW_LOG_WARNING << utils::getFunctionName() << directoryName << " has been created!";
                return crow::response{ 201 };
            }
            CROW_LOG_ERROR << utils::getFunctionName() << "request body is empty!";
            return crow::response { 400, http::messages::bodyRequired.data() };
        });
    }

    void store(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/store").methods("POST"_method)
        ([&application](const crow::request &req) {
            crow::multipart::message_view msg (req);
            const std::string_view *fileBinary { nullptr }; // Store binary data of a file
            std::string_view filepath {};
            std::string_view filename {};

            // Parse multipart map
            for (const auto & [fieldName, part] : msg.part_map) {
                // Find "path" in part map, assign file's path to filepath and log it
                if (fieldName == "path") {
                    filepath = part.body;
                    CROW_LOG_INFO << utils::getFunctionName() << "requested path: " << filepath;
                    continue;
                }
                // Find "file" in part map, assign binary data to filepart variable
                // Search for "Content-Disposition" header, search "filename" in it
                // Assign it to filename variable and log it
                if (fieldName == "file") {
                    fileBinary = &part.body; // Binary data
                    auto header_it = part.headers.find("Content-Disposition");
                    if (header_it == part.headers.end()) {
                        CROW_LOG_ERROR << utils::getFunctionName() << http::messages::contentDispositionMissing;
                        return crow::response{ 400, http::messages::contentDispositionMissing.data() };
                    }
                    for (const auto &[key, value] : header_it->second.params) {
                        CROW_LOG_DEBUG << utils::getFunctionName() << key << " = " << value;
                        if (key == "filename") {
                            filename = value;
                            break;
                        }
                    }
                }
            }
            if (!application.isMountPoint(filepath)) {
                CROW_LOG_ERROR << utils::getFunctionName() << "requested filepath is not a mount-point";
                return crow::response{ 403, http::messages::pathForbidden.data() };
            }

            // Now we need to store files on a drive
            fs::path destinationPath = fs::path(filepath) / fs::path(filename).filename();
            CROW_LOG_WARNING << utils::getFunctionName() << "destinationPath.string(): " << destinationPath.string();
            CROW_LOG_WARNING << utils::getFunctionName() << "destinationPath.filename(): " << destinationPath.filename();
            std::ofstream outfile { destinationPath, std::ios::binary };
            if (fileBinary) {
                CROW_LOG_DEBUG << utils::getFunctionName() << "outFile.write() starts";
                outfile.write(fileBinary->data(), fileBinary->size());
                CROW_LOG_DEBUG << utils::getFunctionName() << "outFile.write() ends";
                outfile.close();
                CROW_LOG_DEBUG << utils::getFunctionName() << "outFile.close()";
                return crow::response{ 200, http::messages::fileUploaded.data() };
            }
            CROW_LOG_CRITICAL << utils::getFunctionName() << filename << ": file part not found";
            return crow::response { 400, http::messages::fileFieldRequired.data() };
        });
    }


}
