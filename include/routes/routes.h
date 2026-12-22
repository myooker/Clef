#ifndef CLEF_ROUTES_H
#define CLEF_ROUTES_H
#include <crow/routing.h>

namespace clef {
    class Application;
}

namespace clef::routes {
    void health(crow::Blueprint&);
    void settings(crow::Blueprint&, Application&);
    void login(crow::Blueprint&, Application&);
    void signup(crow::Blueprint&, Application&);
    void list(crow::Blueprint&, Application&);
    void files(crow::Blueprint&, Application&);
    void rename(crow::Blueprint&, Application&);
    void makeDirectory(crow::Blueprint&, Application&);
    void store(crow::Blueprint&, Application&);
    void cover(crow::Blueprint&, Application&);
    void tags(crow::Blueprint&, Application&);
    void tagMapping(crow::Blueprint&, Application&);
    void getHistory(crow::Blueprint&, Application&);
    void search(crow::Blueprint&, Application&);
    void undo(crow::Blueprint&, Application&);
}

#endif //CLEF_ROUTES_H
