#pragma once

/** \file storage_interface.h \brief Abstract storage backend contract. */
#include <map>
#include <string>
#include "types/query_builder.h"
#include "types/oracle_card.h"
#include "types/update_type.h"

namespace magindex::storage {

    /**
     * \brief Abstract contract for a storage backend.
     * \tparam T Type of batch accepted by this backend.
     */
    template<typename T>
    class StorageBase {
    public:
        StorageBase() = default;

        virtual ~StorageBase() = default;

        /**
         * \brief Apply a batch using the requested replacement strategy.
         * \param data Data to store.
         * \param updateType Patch-card, patch-set, total-reset, or metadata-only (`None`) mode.
         */
        virtual void Store(const T &data, ::UpdateType updateType) = 0;

        /** \brief Remove all stored card and set data. */
        virtual void EmptyStorage() = 0;

        /**
         * \brief Read locally tracked sets and their metadata and printing counts.
         * \param OUTTrackedSets Receives a map from set ID to set metadata.
         */
        virtual void GetAllTrackedSets(std::map<std::string, types::OracleSet>& OUTTrackedSets) = 0;

        /**
         * \brief Run a paginated card query.
         * \param query Filters to apply.
         * \param page Offset and page size.
         * \return Matching Oracle cards and selected printings.
         */
        virtual types::QueryPage QueryForCards(const types::CardQuery &query,
                                               types::PageRequest page = {}) = 0;
    };
}
