#ifndef CLEF_CLEF_H
#define CLEF_CLEF_H

#include <concepts>
#include <filesystem>
#include <string_view>

#include <SQLiteCpp/Database.h>

#include "clefConstants.h"
#include "database/tagHistory.h"
#include "database/users.h"
#include "database/library.h"
#include "authentication/sessionStore.h"

namespace clef {
    namespace fs = std::filesystem;

    template<typename T>
    concept StringOrView = std::same_as<T, std::string> || std::same_as<T, std::string_view>;

    namespace environments {
        constexpr std::string_view useClefId { "CLEF_USEID" };
    }

    class Application {
    private:
        SessionStore m_sessionStore {};
        fs::path m_databasePath { "data/database.db" };
        SQLite::Database m_database;
        storage::Users m_users;
        storage::TagHistory m_tagHistory;
        storage::Library m_library;
        fs::path m_mappingPath { "data/mapping.json" };
        fs::path m_mountPoint { "/music" };
        bool m_useClefId { false };
        int m_port { 18080 };

        [[nodiscard]] bool isExist(std::string_view path) const;
        static bool compare(std::string_view ls, std::string_view rs);
    public:
        Application() = delete;

        explicit
        Application(std::string_view databasePath = defaultDatabasePath,
                    std::string_view mappingPath = defaultMappingPath,
                    std::string_view mountPoint = defaultMountPoint,
                    bool useClefId = defaultClefIdStatus,
                    int port = defaultPort) :
        m_databasePath { databasePath },
        m_database { m_databasePath, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 5000 },
        m_users { m_database },
        m_tagHistory { m_database },
        m_library { m_database },
        m_mappingPath { mappingPath },
        m_mountPoint { mountPoint },
        m_useClefId { useClefId },
        m_port { port } {
            if (!isExist(m_mountPoint.c_str())) {
                throw std::runtime_error ("Mount point does not exist: " + m_mountPoint.string());
            }
        }

        Application(Application &&) = delete;
        Application &operator=(Application &&) = delete;

        SessionStore *getSessionStore() { return &m_sessionStore; }
        SQLite::Database &getDatabase() { return m_database; }
        [[nodiscard]] const storage::TagHistory &getTagHistoryDB() const { return m_tagHistory; }
        [[nodiscard]] const storage::Users &getUsersDB() const { return m_users; }
        [[nodiscard]] const storage::Library &getLibrary() const { return m_library; }
        [[nodiscard]] std::string_view getMountPoint() const { return m_mountPoint.c_str(); }
        [[nodiscard]] bool getClefIdStatus() const { return m_useClefId; }
        [[nodiscard]] int getPort() const { return m_port; }

        [[nodiscard]] bool isMountPoint(std::string_view rpath) const;
        template<StringOrView... Args>
        bool isJsonValid(Args... args) { return !(compare(args, jsonMissingValue) || ...); }

        [[nodiscard]] std::optional<std::string> userLogin(std::string_view username, std::string_view password);
    };
}

#endif // CLEF_CLEF_H
