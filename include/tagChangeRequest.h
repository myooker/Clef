#ifndef CLEF_TAGCHANGEREQUEST_H
#define CLEF_TAGCHANGEREQUEST_H

#include <string>

#include <crow/common.h>
#include <tstring.h>

#include "clefConstants.h"

namespace clef {
    struct TagChangeRequest {
        std::string filePath       { "none" };
        std::string fieldType      { "none" };
        std::string formatType     { "none" };
        TagLib::String replaceWhat { "none", TagLib::String::UTF8 };
        TagLib::String replaceWith { "none", TagLib::String::UTF8 };
        TagLib::String value       { "none", TagLib::String::UTF8 };

        [[nodiscard]] bool isValid(crow::HTTPMethod method) const {
            using HttpMethod = crow::HTTPMethod;
            if (filePath == jsonMissingValue || fieldType == jsonMissingValue || formatType == jsonMissingValue)
                return false;

            switch (method) {
            case HttpMethod::POST:
            case HttpMethod::DELETE:
                return value != jsonMissingValue.data();
            case HttpMethod::PATCH:
                return replaceWhat != jsonMissingValue.data() && replaceWith != jsonMissingValue.data();
            default:
                return false;
            }
        }
    };
}

#endif // CLEF_TAGCHANGEREQUEST_H
