#pragma once

/**
 * \file api_interface.h
 * \brief Public C and C++ APIs for opening, updating, and querying Magindex databases.
 */

#include <stddef.h>

#ifdef __cplusplus
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <vector>

#include "types/card.h"
#include "types/oracle_card.h"
#include "types/query_builder.h"
#include "types/update_type.h"

namespace magindex::storage {
    class CardChunk;
}

namespace magindex::api {
    /**
     * \brief Synchronous C++ access to a Magindex SQLite database.
     *
     * A context owns its database connection and serializes its own database
     * operations. It can query, store processed card batches, read tracked sets,
     * and clear the database. Scryfall downloading and update orchestration are
     * provided by the C API functions below.
     *
     * \note A context is not copyable. Create one context per database connection.
     */
    class Context final {
    public:
        /**
         * \brief Open or create a SQLite database at \p databasePath.
         * \param databasePath Path to the SQLite database file. Parent directories
         *        are created when needed.
         * \throws std::runtime_error If the database or schema cannot be initialized.
         */
        explicit Context(const std::filesystem::path &databasePath);

        /** \brief Close the database connection. */
        ~Context();

        Context(const Context &) = delete;
        Context &operator=(const Context &) = delete;

        /**
         * \brief Query Oracle cards and their matching printings.
         * \param query Filters to apply.
         * \param page Zero-based offset and page size; defaults to the first 50 results.
         * \return A page of distinct Oracle cards with their selected printings.
         * \throws std::invalid_argument If the page or a filter is invalid.
         * \throws std::runtime_error If SQLite cannot execute the query.
         */
        [[nodiscard]] types::QueryPage Query(const types::CardQuery &query,
                                             types::PageRequest page = {});

        /**
         * \brief Store a processed batch using the selected replacement strategy.
         * \param CardChunk Oracle cards, printings, and set records to store.
         * \param updateType Batch mode for card changes. Use `None` to refresh only set metadata.
         * \throws std::invalid_argument If the update type or batch data is invalid.
         * \throws std::runtime_error If the transaction cannot be committed.
         */
        void StoreCards(const storage::CardChunk& CardChunk, ::UpdateType updateType);

        /**
         * \brief Read tracked set metadata and their local printing counts.
         * \param OUTTrackedSets Receives a map from Scryfall set ID to set metadata.
         */
        void GetTrackedSets(std::map<std::string, types::OracleSet>& OUTTrackedSets);

        /** \brief Return distinct set types stored locally in alphabetical order. */
        [[nodiscard]] std::vector<std::string> GetSetTypes();

        /** \brief Return distinct stored promo types and frame effects, sorted within each group. */
        [[nodiscard]] types::TreatmentTags GetTreatmentTags();

        /**
         * \brief Delete all stored cards and sets.
         *
         * The deletion is committed as a single SQLite transaction.
         */
        void Clear();

    private:
        class Impl;
        std::unique_ptr<Impl> impl_;
    };
}

extern "C" {
#endif

/** \brief Opaque handle representing one open Magindex database and update context. */
typedef struct MagindexHandle MagindexHandle;

/** \brief Status returned by the C API. */
typedef enum MagindexStatus {
    /** The operation completed successfully. */
    MAGINDEX_STATUS_OK = 0,
    /** An argument or JSON field was invalid. */
    MAGINDEX_STATUS_INVALID_ARGUMENT = 1,
    /** A filesystem or network I/O operation failed. */
    MAGINDEX_STATUS_IO_ERROR = 2,
    /** A SQLite database operation failed. */
    MAGINDEX_STATUS_DATABASE_ERROR = 3,
    /** A query syntax or card-lookup operation failed. */
    MAGINDEX_STATUS_QUERY_ERROR = 4,
    /** An unexpected internal error occurred. */
    MAGINDEX_STATUS_INTERNAL_ERROR = 5
} MagindexStatus;

/**
 * \brief Open a Magindex handle.
 * \param magindex_path_utf8 Writable directory used for downloaded/import files.
 * \param database_path_utf8 Path to the SQLite database file, not a directory.
 * \param out_handle Receives the new handle. Set to null when opening fails.
 * \return A \ref MagindexStatus value.
 *
 * This function creates the database directory when required and initializes
 * the SQLite schema. Retrieve a diagnostic with \ref magindex_get_last_error
 * when the return value is not \ref MAGINDEX_STATUS_OK.
 */
MagindexStatus magindex_open(const char* magindex_path_utf8, const char *database_path_utf8, MagindexHandle **out_handle);

/**
 * \brief Close a handle and release its database connection.
 * \param handle Handle returned by \ref magindex_open; null is accepted.
 *
 * Do not use the handle after this call or close it while another call is using it.
 */
void magindex_close(MagindexHandle *handle);

/**
 * \brief Bring the local database up to date using Scryfall data.
 * \param handle Handle generated by \ref magindex_open.
 * \return A \ref MagindexStatus value.
 *
 * The call is synchronous and may download card or bulk data. It serializes
 * with other state-changing operations on the same handle. Pass the result to
 * \ref magindex_get_last_error to retrieve a diagnostic on failure.
 */
MagindexStatus magindex_update(MagindexHandle* handle);

/**
 * \brief Refresh every printing in a set.
 * \param handle Handle generated by \ref magindex_open.
 * \param set_id_utf8 Scryfall set ID or set code to patch.
 * \return A \ref MagindexStatus value.
 *
 * The call is synchronous and may perform network requests.
 */
MagindexStatus magindex_patch_set(MagindexHandle* handle, const char* set_id_utf8);

/**
 * \brief Refresh printings for an Oracle card ID.
 * \param handle Handle generated by \ref magindex_open.
 * \param oracle_id_utf8 Scryfall Oracle ID used to look up the card's printings.
 * \return A \ref MagindexStatus value.
 *
 * The call is synchronous and may perform network requests.
 */
MagindexStatus magindex_patch_card(MagindexHandle* handle, const char* oracle_id_utf8);

/**
 * \brief Delete all cards and sets from the database.
 * \param handle Handle generated by \ref magindex_open.
 * \return A \ref MagindexStatus value.
 *
 * This operation is destructive and does not contact Scryfall.
 */
MagindexStatus magindex_clear(MagindexHandle *handle);

/**
 * \brief Query the local database with a UTF-8 JSON object.
 * \param handle Handle generated by \ref magindex_open.
 * \param query_json UTF-8 JSON query object. Supported fields are documented
 *        on the project main page.
 * \param out_result_json Receives a library-allocated, NUL-terminated JSON buffer.
 *        Release it with \ref magindex_free_string.
 * \param out_result_size Receives the number of result bytes, excluding the NUL.
 * \return A \ref MagindexStatus value.
 *
 * Optional pagination fields are `offset` (default 0) and `limit` (default 50,
 * maximum 1000). The result object contains `total_cards`, `offset`, `limit`,
 * `has_more`, and `cards`. The optional `sets` string array matches Scryfall
 * set codes case-insensitively. The optional `exclude_set_types` string array hides
 * printings by exact set type. A card must have at least one printing that
 * passes the set, set-type exclusion, and rarity filters.
 * On failure, output values are reset and a diagnostic is available
 * through \ref magindex_get_last_error.
 */
MagindexStatus magindex_query_json(MagindexHandle *handle, const char *query_json,
                                   char **out_result_json, size_t *out_result_size);

/**
 * \brief Return the set IDs currently tracked in the local database.
 * \param handle Handle generated by \ref magindex_open.
 * \param out_result_json Receives a library-allocated, NUL-terminated JSON object
 *        keyed by Scryfall set ID, with set metadata and local printing counts.
 * \param out_result_size Receives the number of result bytes, excluding the NUL.
 * \return A \ref MagindexStatus value.
 *
 * Release the returned buffer with \ref magindex_free_string.
 */
MagindexStatus magindex_get_tracked_sets_json(MagindexHandle *handle,
                                              char **out_result_json,
                                              size_t *out_result_size);

/**
 * \brief Return the distinct set types in the local database, alphabetically sorted.
 * \param handle Handle generated by \ref magindex_open.
 * \param out_result_json Receives a library-allocated, NUL-terminated JSON array
 *        of strings. An empty database returns `[]`.
 * \param out_result_size Receives the number of result bytes, excluding the NUL.
 * \return A \ref MagindexStatus value.
 *
 * Release the returned buffer with \ref magindex_free_string.
 */
MagindexStatus magindex_get_set_types_json(MagindexHandle *handle,
                                          char **out_result_json, size_t *out_result_size);

/**
 * \brief Return distinct promo types and frame effects stored on local printings.
 * \param handle Handle generated by \ref magindex_open.
 * \param out_result_json Receives a NUL-terminated JSON object with sorted
 *        `promo_types` and `frame_effects` string arrays. Either array may be empty.
 * \param out_result_size Receives the byte length excluding the NUL.
 *
 * Release the returned buffer with \ref magindex_free_string.
 */
MagindexStatus magindex_get_treatment_tags_json(MagindexHandle *handle,
                                                char **out_result_json, size_t *out_result_size);

/**
 * \brief Release a string returned by the C API.
 * \param value Buffer returned by a JSON-returning C API function; null is accepted.
 */
void magindex_free_string(char *value);

/**
 * \brief Copy the most recent diagnostic message into a caller-owned buffer.
 * \param handle Handle whose last error is requested. When null, returns this
 *        thread's most recent open error.
 * \param buffer Destination buffer, or null when querying the required size.
 * \param capacity Destination capacity in bytes.
 * \param required_size Receives the required capacity including the terminating NUL.
 * \return \ref MAGINDEX_STATUS_OK on success, or
 *         \ref MAGINDEX_STATUS_INVALID_ARGUMENT when the destination is too small
 *         or the required-size pointer is null.
 *
 * First call with `buffer == NULL` and `capacity == 0`, allocate the reported
 * number of bytes, then call again to copy the message.
 */
MagindexStatus magindex_get_last_error(MagindexHandle *handle, char *buffer,
                                       size_t capacity, size_t *required_size);

#ifdef __cplusplus
}
#endif
