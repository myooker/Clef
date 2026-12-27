#include "authentication/sessionStore.h"
#include <mutex>
#include "utils.h"
#include "authentication/authConstants.h"

namespace clef {
    std::string SessionStore::createSession(std::uint32_t id) {
        std::string sessionToken { utils::generateId(64) };
        std::scoped_lock lock { m_sessionsMutex };
        m_sessions[sessionToken] = { .id = id, .expiresAt = std::chrono::steady_clock::now() + storage::sessionttl };
        return sessionToken;
    }

    bool SessionStore::validateSession(std::string_view sessionToken) {
        std::shared_lock lock { m_sessionsMutex };
        const auto it = m_sessions.find(sessionToken.data());
        if (it == m_sessions.end()) return false;
        if (std::chrono::steady_clock::now() < it->second.expiresAt) return true;
        return false;
    }
}
