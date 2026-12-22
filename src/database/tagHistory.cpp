#include "database/tagHistory.h"

namespace clef::storage {
    crow::response TagHistory::insertAdd(const TagChangeRequest &tagStruct, const id &idStruct) const {
        int i {};
        SQLite::Statement query(m_database,
        "INSERT INTO tag_history (clefId, action, path, tag, format, new_value) "
        "VALUES (?, ?, ?, ?, ?, ?)");
        query.bind(++i, idStruct.clefId);
        query.bind(++i, add.begin());
        query.bind(++i, tagStruct.filePath);
        query.bind(++i, tagStruct.fieldType);
        query.bind(++i, tagStruct.formatType);
        query.bind(++i, tagStruct.value.to8Bit(true));
        query.exec();

        return crow::response{ 200 };
    }

    crow::response TagHistory::insertEdit(const TagChangeRequest &tagStruct, const id &idStruct) const {
        int i {};
        SQLite::Statement query(m_database,
        "INSERT INTO tag_history (clefId, action, path, tag, format, old_value, new_value) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)");
        query.bind(++i, idStruct.clefId);
        query.bind(++i, change.begin());
        query.bind(++i, tagStruct.filePath);
        query.bind(++i, tagStruct.fieldType);
        query.bind(++i, tagStruct.formatType);
        query.bind(++i, tagStruct.replaceWhat.to8Bit(true));
        query.bind(++i, tagStruct.replaceWith.to8Bit(true));
        query.exec();

        return crow::response{ 200 };
    }

    crow::response TagHistory::insertRemove(const TagChangeRequest &tagStruct, const id &idStruct) const {
        int i {};
        SQLite::Statement query(m_database,
            "INSERT INTO tag_history (clefId, action, path, tag, format, old_value) "
        "VALUES (?, ?, ?, ?, ?, ?)");
        query.bind(++i, idStruct.clefId);
        query.bind(++i, remove.begin());
        query.bind(++i, tagStruct.filePath);
        query.bind(++i, tagStruct.fieldType);
        query.bind(++i, tagStruct.formatType);
        query.bind(++i, tagStruct.value.to8Bit(true));
        query.exec();

        return crow::response{ 200 };
    }

    crow::response TagHistory::deleteFile(const std::string &path) const {
        SQLite::Statement deletePath(m_database,
        "DELETE FROM tag_history WHERE path = ?");
        deletePath.bind(1, path);
        deletePath.exec();

        return crow::response{ 200 };
    }

    SQLite::Statement TagHistory::getHistory(const std::string &identifier, HistoryLookup lookup) const {
        const std::string clause {
            lookup == HistoryLookup::ClefId ? "clefId = ?" : "path = ?"
        };
        SQLite::Statement query (m_database,
            "SELECT id, path, clefId, action, tag, old_value, new_value, changed_at "
            "FROM tag_history WHERE " + clause + " ORDER BY changed_at DESC"
        );
        query.bind(1, identifier);

        return query;
    }

    std::optional<UndoTarget> TagHistory::getUndoTarget(int id, std::string_view clefId, std::string_view path) const {
        UndoTarget target { .id = id, .clefId = std::string(clefId), .path = std::string(path) };
        SQLite::Statement query (m_database,
            "SELECT tag, format FROM tag_history WHERE id = ? AND (clefId = ? OR path = ?)"
        );
        query.bind(1, target.id);
        query.bind(2, target.clefId);
        query.bind(3, target.path);
        if (!query.executeStep())
            return std::nullopt;
        target.tag = query.getColumn("tag").getString();
        target.format = query.getColumn("format").getString();

        return target;
    }

    static void bindUndoTarget(SQLite::Statement &query, const UndoTarget &target) {
        query.bind(1, target.id);
        query.bind(2, target.clefId);
        query.bind(3, target.path);
        query.bind(4, target.tag);
        query.bind(5, target.format);
    }

    SQLite::Statement TagHistory::getUndoHistory(const UndoTarget &target) const {
        SQLite::Statement query(m_database,
            std::string("SELECT action, old_value, new_value FROM tag_history") + undoFilter + " ORDER BY id DESC");
        bindUndoTarget(query, target);
        return query;
    }

    void TagHistory::deleteUndoHistory(const UndoTarget &target) const {
        SQLite::Statement query(m_database, std::string("DELETE FROM tag_history") + undoFilter);
        bindUndoTarget(query, target);
        query.exec();
    }
} // program
