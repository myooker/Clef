#ifndef CLEF_LIBRARY_H
#define CLEF_LIBRARY_H

#include <filesystem>
#include <stop_token>
#include <string>
#include <unistd.h>
#include <unordered_set>
#include <nlohmann/json.hpp>

#include <SQLiteCpp/SQLiteCpp.h>
#include <sys/inotify.h>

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
        [[nodiscard]] json search(std::string_view query) const;
        [[nodiscard]] std::vector<std::string> getDirectories() const;
    };

    class Watcher {
    private:
        const Library &m_library;
        const int m_fd { inotify_init1(IN_NONBLOCK) };
        static constexpr uint32_t m_mask =
            IN_ONLYDIR | IN_CREATE | IN_CLOSE_WRITE | IN_DELETE | IN_MODIFY | IN_MOVED_FROM | IN_MOVED_TO | IN_DELETE_SELF | IN_DONT_FOLLOW;

        std::unordered_map<int, std::string> m_paths {};
        std::unordered_map<uint32_t, std::string> m_pendingMoves {};
        std::unordered_set<std::string> m_dirtyDirectories {};

        int addWatch(std::string_view);
        void addSubtreeWatches(std::string_view);
        void removeSubtreeWatches(std::string_view);
        void removeAllWatches();
        void updateSubtreeWatcher(std::string_view, std::string_view);
    public:
        explicit Watcher(const Library &lib)
            : m_library(lib) {}

        ~Watcher() {
            close(m_fd);
        }

        void run(const std::filesystem::path &mountPoint, std::stop_token stop);
    };
}

#endif // CLEF_LIBRARY_H