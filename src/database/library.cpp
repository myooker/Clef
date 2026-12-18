#include "database/library.h"

#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include <crow/logging.h>
#include <fileref.h>

#include "format_handlers/factory.h"

namespace fs = std::filesystem;

namespace clef::storage {
    void Library::scan(const fs::path &mountPoint, std::stop_token stop) const {
        CROW_LOG_INFO << "Library scan started on " << mountPoint;

        SQLite::Database scanDatabase { m_database.getFilename(), SQLite::OPEN_READWRITE, 5000 };

        std::unordered_map<std::string, std::pair<std::int64_t, std::int64_t>> stored;
        SQLite::Statement select { scanDatabase, "SELECT path, size, mtime FROM library" };
        while (select.executeStep())
            stored[select.getColumn(0).getString()] = { select.getColumn(1).getInt64(), select.getColumn(2).getInt64() };

        std::vector<Entry> changed;

        std::error_code error;
        fs::recursive_directory_iterator it { mountPoint, fs::directory_options::skip_permission_denied, error };
        for (; it != fs::recursive_directory_iterator(); it.increment(error)) {
            if (stop.stop_requested()) return;
            if (it->is_symlink()) continue;

            Entry entry { .path = it->path().string(), .directory = it->is_directory() };
            if (!entry.directory)
                entry.size = static_cast<std::int64_t>(it->file_size());
            entry.mtime = std::chrono::file_clock::to_sys(it->last_write_time()).time_since_epoch().count();

            if (const auto found = stored.find(entry.path); found != stored.end()) {
                const bool same = found->second == std::pair { entry.size, entry.mtime };
                stored.erase(found);
                if (same) continue;
            }

            const auto handler = music::handler::Factory::create(it->path().extension().string());
            if (handler && !TagLib::FileRef { entry.path.c_str() }.isNull()) {
                entry.title = handler->getTitle(entry.path).value_or("");
                entry.artist = handler->getArtist(entry.path).value_or("");
                entry.album = handler->getAlbum(entry.path).value_or("");
                entry.genre = handler->getGenre(entry.path).value_or("");
            }
            CROW_LOG_DEBUG << "Library scan: " << entry.path;
            changed.push_back(std::move(entry));
        }

        if (error) {
            CROW_LOG_ERROR << "Library scan stopped at " << mountPoint << ": " << error.message();
            return;
        }

        SQLite::Transaction transaction { scanDatabase };
        SQLite::Statement insert { scanDatabase,
            "INSERT OR REPLACE INTO library (path, directory, size, mtime, title, artist, album, genre) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)" };
        for (const auto &entry : changed) {
            insert.bind(1, entry.path);
            insert.bind(2, entry.directory ? 1 : 0);
            insert.bind(3, entry.size);
            insert.bind(4, entry.mtime);
            insert.bind(5, entry.title);
            insert.bind(6, entry.artist);
            insert.bind(7, entry.album);
            insert.bind(8, entry.genre);
            insert.exec();
            insert.reset();
        }
        SQLite::Statement remove { scanDatabase, "DELETE FROM library WHERE path = ?" };
        for (const auto &[path, values] : stored) {
            remove.bind(1, path);
            remove.exec();
            remove.reset();
        }
        transaction.commit();

        CROW_LOG_INFO << "Library scan: " << changed.size() << " changed, " << stored.size() << " removed";
    }

    json Library::search(std::string_view query) const {
        SQLite::Statement select { m_database, R"(
            SELECT path, title, artist, album, directory FROM library
            WHERE (directory = 1 AND path LIKE :pattern)
               OR (directory = 0 AND (title LIKE :pattern OR artist LIKE :pattern OR album LIKE :pattern))
            ORDER BY directory DESC, path COLLATE NOCASE ASC, path ASC;
        )"};
        const auto pattern = "%" + std::string(query) + "%";
        select.bind(":pattern", pattern);
        json result = json::array();
        while (select.executeStep()) {
            const auto path = select.getColumn(0).getString();
            const bool directory = select.getColumn(4).getInt() != 0;

            json t = { { "path", path }, { "directory", directory } };
            if (!directory) {
                t["title"] = select.getColumn(1).getString();
                t["artist"] = select.getColumn(2).getString();
                t["album"] = select.getColumn(3).getString();
            }
            result.push_back(std::move(t));
        }
        return result;
    }
}
