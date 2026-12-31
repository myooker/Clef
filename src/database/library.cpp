#include "database/library.h"

#include <chrono>
#include <unordered_map>
#include <utility>
#include <vector>
#include <unistd.h>

#include <crow/logging.h>
#include <fileref.h>
#include <unordered_set>

#include "utils.h"
#include "format_handlers/factory.h"

namespace fs = std::filesystem;

namespace clef::storage {
    void Library::scan(const fs::path &path, std::stop_token stop) const {
        CROW_LOG_INFO << "Library scan started on " << path;

        SQLite::Database scanDatabase { m_database.getFilename(), SQLite::OPEN_READWRITE, 5000 };

        std::unordered_map<std::string, std::pair<std::int64_t, std::int64_t>> stored;
        SQLite::Statement select { scanDatabase, R"(
            SELECT path, size, mtime FROM library
            WHERE path LIKE ?;
        )" };
        select.bind(1, path/"%");
        while (select.executeStep())
            stored[select.getColumn(0).getString()] = { select.getColumn(1).getInt64(), select.getColumn(2).getInt64() };

        std::vector<Entry> changed;

        std::error_code error;
        fs::recursive_directory_iterator it { path, fs::directory_options::skip_permission_denied, error };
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
            CROW_LOG_ERROR << "Library scan stopped at " << path << ": " << error.message();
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
        for (const auto &[spath, values] : stored) {
            remove.bind(1, spath);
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

    std::vector<std::string> Library::getDirectories() const {
        SQLite::Database db { m_database.getFilename(), SQLite::OPEN_READONLY, 5000};
        SQLite::Statement query { db, "SELECT path FROM library WHERE directory == 1;" };
        std::vector<std::string> directories;
        while (query.executeStep())
            directories.push_back(std::move(query.getColumn(0).getString()));
        return directories;
    }

    int Watcher::addWatch(const std::string_view path) {
        const int wd { inotify_add_watch(m_fd, path.data(), m_mask) };
        if (wd < 0) {
            CROW_LOG_DEBUG << utils::getFunctionName() << ": Cannot watch " << std::strerror(errno);
        }
        CROW_LOG_DEBUG << utils::getFunctionName() << ": [" << wd << "] watching path: " << path;
        m_paths[wd] = path;
        return wd;
    }

    void Watcher::addSubtreeWatches(const std::string_view path) {
        std::error_code ec;
        fs::recursive_directory_iterator it { path, fs::directory_options::skip_permission_denied, ec };
        for (; it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (it->is_symlink()) continue;
            if (it->is_regular_file()) continue;
            addWatch(it->path().c_str());
        }
        if (ec) CROW_LOG_ERROR << utils::getFunctionName() << ": " << ec.message();
    }

    void Watcher::removeSubtreeWatches(const std::string_view path) {
        const std::string root { path };
        const auto prefix = root + "/";

        std::erase_if(m_paths, [&](const auto &entry) {
            const auto &[wd, watchedPath] = entry;

            if (watchedPath != root && !watchedPath.starts_with(prefix))
                return false;

            if (inotify_rm_watch(m_fd, wd) < 0 && errno != EINVAL) {
                CROW_LOG_ERROR << "Cannot remove watch: " << std::strerror(errno);
                return false;
            }
            return true;
        });
    }

    void Watcher::removeAllWatches() {
        for (auto &[wd, path] : m_paths) {
            CROW_LOG_DEBUG << utils::getFunctionName() << "[" << wd << "] removing watch from - " << path;
            inotify_rm_watch(m_fd, wd);
        }
    }

    void Watcher::updateSubtreeWatcher(std::string_view oldPath, std::string_view newPath) {
        for (auto &path : m_paths | std::views::values) {
            if (path == oldPath || path.starts_with(std::string(oldPath)+"/")) {
                path.replace(0, oldPath.size(), newPath);
            }
        }
    }

    void Watcher::run(const std::filesystem::path &mountPoint, std::stop_token stop) {
        alignas(inotify_event)char buff [BUFSIZ];

        addWatch(mountPoint.c_str());
        for (const auto &path : m_library.getDirectories()) {
            addWatch(path);
        }

        pollfd pollfd { .fd = m_fd, .events = POLLIN };
        while (!stop.stop_requested()) {
            int ret = poll(&pollfd, 1, 1500);
            if (ret < 0) {
                CROW_LOG_ERROR << __PRETTY_FUNCTION__ << " pollfd failed: " << strerror(errno);
                throw std::runtime_error(std::strerror(errno));
            }
            if (ret == 0) {
                if (!m_dirtyDirectories.empty()) {
                    for (const auto &p : m_dirtyDirectories)
                        m_library.scan(p, stop);
                    m_dirtyDirectories.clear();
                }
                for (const auto &p : m_pendingMoves | std::views::values) {
                    removeSubtreeWatches(p);
                }
                m_pendingMoves.clear();
                continue;
            }

            ssize_t bytesRead = read(m_fd, buff, sizeof(buff));
            ssize_t offset = 0;
            while (offset < bytesRead) {
                const auto *event = reinterpret_cast<struct inotify_event*>(buff + offset);
                offset += sizeof(inotify_event) + event->len;

                const auto it = m_paths.find(event->wd);
                if (it == m_paths.end()) continue;

                const std::string parentDirectory { it->second };
                const std::string fileName { event->len > 0 ? event->name : "" };
                const std::string fullPath = std::string(parentDirectory+"/").append(fileName);

                if (event->mask & IN_Q_OVERFLOW) {
                    CROW_LOG_CRITICAL << utils::getFunctionName() << "[IN_Q_OVERFLOW] overflow occurred! Starting full library re-scan...";
                    removeAllWatches();
                    m_paths.clear(); m_pendingMoves.clear(); m_dirtyDirectories.clear();
                    m_library.scan(mountPoint, stop);
                    addSubtreeWatches(mountPoint.c_str());
                    break;
                }

                if (event->mask & IN_DELETE_SELF) {
                    CROW_LOG_DEBUG << utils::getFunctionName() << "[IN_DELETE_SELF] " << "name: " << event->name << " cookie: " << event->cookie << " wd: " << event->wd;
                    m_paths.erase(event->wd);
                }

                if (event->mask & (IN_CREATE | IN_DELETE | IN_CLOSE_WRITE)) {
                    CROW_LOG_DEBUG << utils::getFunctionName() << "[IN_CREATE/IN_DELETE/IN_CLOSE_WRITE] " << "name: " << event->name << " cookie: " << event->cookie << " wd: " << event->wd;
                    if (event->mask & IN_ISDIR) {
                        CROW_LOG_DEBUG << utils::getFunctionName() << "[IN_ISDIR] " << "name: " << event->name << " cookie: " << event->cookie << " wd: " << event->wd;
                        addWatch(fullPath);
                    }
                    m_dirtyDirectories.insert(parentDirectory);
                }

                if (event->mask & IN_MOVED_FROM) {
                    CROW_LOG_DEBUG << utils::getFunctionName() << "[IN_MOVED_FROM] \ncookie: " << event->cookie << "\nname: " << event->name;
                    m_pendingMoves[event->cookie] = fullPath;
                    m_dirtyDirectories.insert(parentDirectory);
                }

                if (event->mask & IN_MOVED_TO) {
                    CROW_LOG_DEBUG << utils::getFunctionName() << "[IN_MOVED_TO] \ncookie: " << event->cookie << "\nname: " << event->name;
                    auto oldPath = m_pendingMoves.contains(event->cookie) ? m_pendingMoves[event->cookie] : "";
                    m_dirtyDirectories.insert(parentDirectory);
                    if (oldPath.empty()) continue;
                    updateSubtreeWatcher(oldPath, fullPath);
                }
            }
        }
    }
}
