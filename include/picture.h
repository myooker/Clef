#ifndef CLEF_PICTURE_H
#define CLEF_PICTURE_H

#include <string>

#include <crow/http_response.h>

#include "clefConstants.h"

namespace clef::music::tag {
    // Demo implementation
    struct Picture {
        crow::response response { 501, http::messages::coverNotSupported.data() };
        std::string mimeType {};
        std::string data {};
        int height {};
        int width {};
    };
}

#endif // CLEF_PICTURE_H
