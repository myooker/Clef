#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <crow.h>
#include <CLI/CLI.hpp>
#include <crow/compression.h>
#include <crow/middlewares/cors.h>
#include <crow/middlewares/cookie_parser.h>
#include <nlohmann/json.hpp>
#include <sodium.h>

#include "authentication/authMiddleware.h"
#include "clef.h"
#include "clefConstants.h"
#include "database/library.h"
#include "tagMapping.h"
#include "utils.h"
#include "format_handlers/factory.h"
#include "routes/routes.h"

using HttpApp = crow::App<crow::CORSHandler, crow::CookieParser, clef::AuthMiddleware>;
using json = nlohmann::json;
namespace fs = std::filesystem;

int main (int argc, char **argv) {
    using namespace clef::music;
    using namespace clef::music::handler;

    if (sodium_init() < 0) {
        CROW_LOG_ERROR << "Failed to initialize libsodium";
        return EXIT_FAILURE;
    }

    std::unique_ptr<clef::Application> application;
    int debugLevel {};
    auto logLevel { crow::LogLevel::Info };

    {
        CLI::App cli {
            "Backend API that edits music file tags (ID3/Vorbis) on request from a web‑based editor.",
            clef::name.data()
        };

        std::string databasePath { clef::defaultDatabasePath };
        std::string mappingPath { clef::defaultMappingPath };
        std::string mountPoint { clef::defaultMountPoint };
        bool useClefId { clef::defaultClefIdStatus };
        int port { clef::defaultPort };

        cli.add_option("-m,--mount-point", mountPoint,
                "The directory of your music library")->required();
        cli.add_option("-p,--port", port,
            "The application's port to bind in. Default is 18080.")->default_val(18080);
        cli.add_option("-l,--log-level", debugLevel,
                "temp")->default_val(crow::LogLevel::INFO);
        cli.add_option("--database-path", databasePath,
            "Database path location. Default is /");
        cli.add_flag("--use-clefid", useClefId, "");
        CLI11_PARSE(cli, argc, argv);

        const char *clefId = std::getenv(clef::environments::useClefId.data());
        if (clefId) {
            useClefId = clef::utils::parseBool(clefId).value_or(false);
        }

        try {
            application = std::make_unique<clef::Application>(
                databasePath,
                mappingPath,
                mountPoint,
                useClefId,
                port
            );
            tag::getTagMap(); // just creates a static tagMap
        } catch (std::exception &e) {
            CROW_LOG_CRITICAL << e.what();
            return EXIT_FAILURE;
        }
    }

    switch (debugLevel) {
        case 0: logLevel = crow::LogLevel::DEBUG; break;
        case 1: logLevel = crow::LogLevel::INFO; break;
        case 2: logLevel = crow::LogLevel::WARNING; break;
        case 3: logLevel = crow::LogLevel::ERROR; break;
        case 4: logLevel = crow::LogLevel::CRITICAL; break;
        default: logLevel = crow::LogLevel::INFO; break;
    }

    HttpApp app;
    app.get_middleware<clef::AuthMiddleware>().setSessionStore(application->getSessionStore());
    crow::Blueprint api { "api" };
    crow::Blueprint auth { "auth" };

    CROW_LOG_INFO << clef::name << " v" << clef::version << " is running now";
    CROW_LOG_INFO << "Mountpoint: " << application->getMountPoint();
    CROW_LOG_INFO << "Listenting port: " << application->getPort();

    std::jthread scanner { [&](std::stop_token stop) {
        try {
            const auto &library { application->getLibrary() };
            const auto mountpoint { application->getMountPoint() };

            library.scan(mountpoint, stop);
            if (stop.stop_requested()) return;

            clef::storage::Watcher watcher { library };
            watcher.run(mountpoint, stop);
        } catch (std::exception &e) {
            CROW_LOG_ERROR << "Library initialScan failed: " << e.what();
        }
    } };

    clef::routes::health(api);
    clef::routes::settings(api, *application);
    clef::routes::login(auth, *application);
    clef::routes::signup(auth, *application);
    clef::routes::list(api, *application);
    clef::routes::files(api, *application);
    clef::routes::rename(api, *application);
    clef::routes::makeDirectory(api, *application);
    clef::routes::store(api, *application);
    clef::routes::cover(api, *application);
    clef::routes::tags(api, *application);
    clef::routes::tagMapping(api, *application);
    clef::routes::getHistory(api, *application);
    clef::routes::search(api, *application);
    clef::routes::undo(api, *application);

    app.loglevel(logLevel);
    app.register_blueprint(auth);
    app.register_blueprint(api);
    app.use_compression(crow::compression::GZIP);
    app.port(application->getPort()).multithreaded().run();

    return 0;
}
