#pragma once

/** \file sqlite_storage.h \brief SQLite storage implementation. */

#include <filesystem>
#include <cstdint>
#include <map>
#include <memory>
#include <SQLiteCpp/Database.h>

#include "storage/card_chunk_storage.h"

namespace magindex::storage {

    /**
     * \brief SQLite implementation of `CardChunkStorage`.
     *
     * Opening a storage object creates the database file and initializes the
     * schema when necessary. Each store or clear operation is transactional.
     */
    class SQLiteStorage final : public CardChunkStorage {
        public:

        /**
         * \brief Low-level database connection holder used by the implementation.
         *
         * Exposed to permit construction around an existing SQLiteCpp connection.
         */
        class Impl {
        public:
            Impl() = delete;
            explicit Impl(const std::filesystem::path &databasePath);

            SQLite::Database database;
        };


        SQLiteStorage() = delete;

        /**
         * \brief Open or create a database at \p databasePath.
         * \param databasePath SQLite database file path; `:memory:` creates an in-memory database.
         * \throws std::runtime_error If the database or schema cannot be initialized.
         */
        explicit SQLiteStorage(const std::filesystem::path& databasePath);

        /**
         * \brief Construct storage around an existing implementation object.
         * \param databaseConnection Non-null connection holder.
         * \throws std::invalid_argument If \p databaseConnection is null.
         */
        explicit SQLiteStorage(std::unique_ptr<Impl> databaseConnection);

        /** \brief Close the SQLite connection. */
        ~SQLiteStorage() override;

        SQLiteStorage(const SQLiteStorage &) = delete;

        SQLiteStorage &operator=(const SQLiteStorage &) = delete;

        /** \copydoc StorageBase::Store */
        void Store(const CardChunk &cards, ::UpdateType updateType) override;

        /** \copydoc StorageBase::EmptyStorage */
        void EmptyStorage() override;

        /** \copydoc StorageBase::GetAllTrackedSets */
        void GetAllTrackedSets(std::map<std::string, types::OracleSet> &OUTTrackedSets) override;

        /** \brief Return distinct set types in alphabetical order. */
        [[nodiscard]] std::vector<std::string> GetSetTypes();

        /** \brief Return distinct stored promo types and frame effects, sorted within each group. */
        [[nodiscard]] types::TreatmentTags GetTreatmentTags();

        /** \copydoc StorageBase::QueryForCards */
        types::QueryPage QueryForCards(const types::CardQuery &query,
                                       types::PageRequest page = {}) override;

    private:

        std::unique_ptr<Impl> impl_;
    };
}
