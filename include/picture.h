#ifndef CLEF_PICTURE_H
#define CLEF_PICTURE_H

#include <string>

namespace clef::music::tag {
    struct Picture {
        std::string data {};
        std::string description {};
        std::string pictureType {};
        std::string mimeType {};
        int width {};
        int height {};
        int numColors {};
        int colorDepth {};
    };
}

#endif // CLEF_PICTURE_H
