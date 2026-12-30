#ifndef CLEF_LIBRARY_H
#define CLEF_LIBRARY_H

#include <filesystem>
#include <stop_token>
#include <string>
#include <nlohmann/json.hpp>

#include <SQLiteCpp/SQLiteCpp.h>

namespace clef::storage {
    using json = nlohmann::json;

    struct Entry {
        std::string path;
        bool directory {};
        std::int64_t size {};
        std::int64_t mtime {};
        std::string title;
        std::string artist;
        std::string album;
        std::string genre;
    };

    class Library {
    private:
        SQLite::Database m_database;
    public:
        explicit Library(const std::filesystem::path &path)
            : m_database(path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 5000)
        {
            m_database.exec(R"(
                CREATE TABLE IF NOT EXISTS library (
                    path        TEXT    PRIMARY KEY,
                    directory   INTEGER NOT NULL,
                    size        INTEGER NOT NULL,
                    mtime       INTEGER NOT NULL,
                    title       TEXT,
                    artist      TEXT,
                    album       TEXT,
                    genre       TEXT
                )
            )");
        }

        void scan(const std::filesystem::path &mountPoint, std::stop_token stop) const;
        void scan(const std::filesystem::path &path, std::stop_token stop) const;
        json search(std::string_view query) const;
        void watch(const std::filesystem::path &mountPoint, std::stop_token stop);
    };
}

#endif // CLEF_LIBRARY_H
