#include <crow/app.h>
#include <crow/routing.h>

namespace clef::routes {
    void health(crow::Blueprint &bp) {
        CROW_BP_ROUTE(bp, "/health")
        ([] {
            return crow::response { 200 };
        });
    }
}
