#ifndef CLEF_AUTHCONSTANTS_H
#define CLEF_AUTHCONSTANTS_H

namespace clef::storage {
    inline constexpr std::chrono::seconds sessionttl { std::chrono::hours { 24 * 7 } };
}

#endif //CLEF_AUTHCONSTANTS_H