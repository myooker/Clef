#ifndef CLEF_USERSDATABASE_H
#define CLEF_USERSDATABASE_H

#include <SQLiteCpp/Database.h>
#include <cstdint>
#include <optional>
#include <string_view>

#include "utils.h"

namespace clef::storage {
    class Users {
    private:
        static constexpr std::string_view m_tableName { "users" };
        SQLite::Database m_database;
        void createAdminUser() const;
        [[nodiscard]] std::string hashPassword(std::string_view password) const;
        [[nodiscard]] bool compareHash(std::string_view hash, std::string_view password) const;
    public:
        explicit Users(const std::filesystem::path &database)
            : m_database(database, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 5000) {
            m_database.exec(R"(
                CREATE TABLE IF NOT EXISTS users (
                    id           INTEGER  PRIMARY KEY,
                    username     TEXT     NOT NULL,
                    password     TEXT     NOT NULL
                )
            )");
            if (m_database.execAndGet("SELECT COUNT(*) FROM users;").getInt() <= 0) {
                createAdminUser();
            }
        }

        [[nodiscard]] std::optional<bool> createUser(std::string_view username, std::string_view password) const;
        [[nodiscard]] std::uint32_t getUserId(std::string_view username) const;
        [[nodiscard]] std::optional<bool> deleteUser(std::uint32_t id) const;
        [[nodiscard]] std::optional<bool> deleteUser(std::string_view username) const;
        [[nodiscard]] bool isUsernameTaken(std::string_view username) const;
        [[nodiscard]] bool validatePassword(std::string_view username, std::string_view password) const;
        //std::optional<bool> updateUser() const;
    };
}

#endif // CLEF_USERSDATABASE_H
