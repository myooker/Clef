#include <crow/app.h>
#include <crow/routing.h>

#include "authentication/authConstants.h"
#include "clef.h"

namespace clef::routes {
    using namespace nlohmann;
    void login(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/login").methods("POST"_method)
        ([&application](const crow::request &req) {
            crow::response res;
            const json reqbody = json::parse(req.body);
            std::string username { reqbody.value("username", clef::jsonMissingValue.data()) };
            std::string password { reqbody.value("password", clef::jsonMissingValue.data()) };

            auto sessionToken = application.userLogin(username, password);
            if (!sessionToken) {
                return crow::response { 401, "Wrong username or password." };
            }
            res.set_header(
              "Set-Cookie",
              "clef_session="+*sessionToken+
              "; HttpOnly; SameSite=Lax; Path=/; Max-Age="+std::to_string(storage::sessionttl.count())
            );
            res.set_header("Cache-Control", "no-cache");

            return res;
        });
    }

    void signup(crow::Blueprint &bp, Application &application) {
        CROW_BP_ROUTE(bp, "/signup").methods("POST"_method)
        ([&application](const crow::request &req) {
            const json reqbody = json::parse(req.body);
            std::string username { reqbody.value("username", clef::jsonMissingValue.data()) };
            std::string password { reqbody.value("password", clef::jsonMissingValue.data()) };

            CROW_LOG_WARNING << utils::getFunctionName() << username;
            CROW_LOG_WARNING << utils::getFunctionName() << password;

            if (application.getUsersDB().createUser(username, password)) {
                CROW_LOG_WARNING << utils::getFunctionName() << username << " is created successfully";
                return crow::response { 200 };
            }

            CROW_LOG_WARNING << utils::getFunctionName() << username << " is taken. Please choose something else!";
            return crow::response { 500, "This username is already taken." };
        });
    }
}
