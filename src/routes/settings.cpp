#include <crow/app.h>
#include <crow/routing.h>
#include <nlohmann/json_fwd.hpp>
#include "clef.h"

namespace clef::routes {
    using json = nlohmann::json;
    void settings(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/settings").methods("GET"_method)
        ([&application](const crow::request &req) {
            json j = {
                {"clef_id", application.getClefIdStatus()},
                {"mountpoint", application.getMountPoint()},
                {"version", version },
            };
            crow::response response { j.dump() };
            response.set_header("Content-Type", "application/json");
            return response;
        });
    }
}