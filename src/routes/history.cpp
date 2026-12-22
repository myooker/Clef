#include <crow/app.h>
#include <crow/routing.h>

#include "clef.h"

namespace clef::routes {
    using namespace nlohmann;
    void getHistory(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/history").methods("GET"_method)
        ([&application](const crow::request &req) {
            using storage::HistoryLookup;
            const char *fileIdentifier = req.url_params.get("identifier");
            if (!fileIdentifier || !*fileIdentifier)
                return crow::response { 400, "Missing identifier" };
            const auto lookup = application.getClefIdStatus()
                ? HistoryLookup::ClefId : HistoryLookup::Path;
            auto query = application.getTagHistoryDB().getHistory(fileIdentifier, lookup);
            json result = json::array();

            while (query.executeStep()) {
                int i { -1 };
                result.push_back({
                    {"id",              query.getColumn(++i).getInt()},
                    {"path",            query.getColumn(++i).getString()},
                    {"clef_id",         query.getColumn(++i).getString()},
                    {"action",          query.getColumn(++i).getString()},
                    {"tag",             query.getColumn(++i).getString()},
                    {"old_value",       query.getColumn(++i).getString()},
                    {"new_value",       query.getColumn(++i).getString()},
                    {"changed_at",      query.getColumn(++i).getString()},
                });
            }
            crow::response response { result.dump() };
            response.set_header("Content-Type", "application/json");

            return response;
            });
    }
}
