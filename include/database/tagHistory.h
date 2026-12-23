#ifndef CLEF_TAGHISTORYDATABASE_H
#define CLEF_TAGHISTORYDATABASE_H

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include <SQLiteCpp/SQLiteCpp.h>
#include <crow/http_response.h>
#include <crow/logging.h>

#include "tagChangeRequest.h"

namespace clef::storage {
    constexpr std::string_view add { "add" };
    constexpr std::string_view change { "change" };
    constexpr std::string_view remove { "remove" };
    constexpr std::string_view rollback { "rollback" };

    struct id {
        std::string clefId { "NULL" };
        std::string action { "NULL" };
    };

    enum class HistoryLookup {
        Path,
        ClefId
    };

    struct UndoTarget {
        int id {};
        std::string clefId {};
        std::string path {};
        std::string tag {};
        std::string format {};
    };

    class TagHistory {
    private:
        static constexpr char undoFilter[] =
            " WHERE id >= ? AND (clefId = ? OR path = ?) AND tag = ? AND format IS ?";
        SQLite::Database m_database;
    public:
        explicit TagHistory(const std::filesystem::path &path)
            : m_database(path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 5000)
        {
            m_database.exec(R"(
                CREATE TABLE IF NOT EXISTS tag_history (
                    id           INTEGER PRIMARY KEY AUTOINCREMENT,
                    path         TEXT    NOT NULL,
                    clefId       TEXT,
                    action       TEXT    NOT NULL,
                    tag          TEXT    NOT NULL,
                    format       TEXT,
                    old_value    TEXT,
                    new_value    TEXT,
                    changed_at   TEXT NOT NULL DEFAULT (datetime('now'))
                )
            )");
            SQLite::Statement tableInfo { m_database, "PRAGMA table_info(tag_history)" };
            bool hasLegacyId { false };
            bool hasFormatCol { false };
            while (tableInfo.executeStep()) {
                const auto name = tableInfo.getColumn("name").getString();
                if (name == "rteid") hasLegacyId = true;
                if (name == "format") hasFormatCol = true;
            }
            if (hasLegacyId) {
                CROW_LOG_WARNING << "Migrating database: renaming column 'rteid' to 'clefid'";
                m_database.exec("ALTER TABLE tag_history RENAME COLUMN rteid TO clefid");
            }
            if (!hasFormatCol) {
                CROW_LOG_WARNING << "Migrating database: adding history column 'format'";
                m_database.exec("ALTER TABLE tag_history ADD COLUMN format TEXT");
            }
            CROW_LOG_WARNING << "Database migration completed";
        }

        crow::response insertAdd(const TagChangeRequest &tagStruct, const id &idStruct) const;
        crow::response insertRemove(const TagChangeRequest &tagStruct, const id &idStruct) const;
        crow::response insertEdit(const TagChangeRequest &tagStruct, const id &idStruct) const;
        crow::response deleteFile(const std::string &path) const;
        SQLite::Statement getHistory(const std::string &identifier, HistoryLookup lookup) const;
        std::optional<UndoTarget> getUndoTarget(int id, std::string_view clefId, std::string_view path) const;
        SQLite::Statement getUndoHistory(const UndoTarget &target) const;
        void deleteUndoHistory(const UndoTarget &target) const;
    };
}

#endif // CLEF_TAGHISTORYDATABASE_H
