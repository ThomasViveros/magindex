#pragma once

/** \file card_chunk_storage.h \brief Storage batch and card-chunk interface. */

#include <vector>

#include "storage_interface.h"
#include "types/card.h"


namespace magindex::storage {

    /**
     * \brief Batch of Oracle cards, printings, and set records for storage.
     *
     * Cards are keyed by Oracle ID. Sets are keyed by Scryfall set ID.
     */
    class CardChunk {
    public:
        std::map<std::string, types::OracleSet> Sets; ///< Sets represented in this batch.
        std::map<std::string, types::OracleCard> cards; ///< Oracle cards and their printings.
        std::map<std::string, std::string> SetIconSvgUris; ///< Set icon updates keyed by Scryfall set ID.
        std::vector<types::OracleSet> SetCatalog; ///< Set metadata updates without printing replacement.
    };

    /** \brief Storage interface specialized for `CardChunk` batches. */
    class CardChunkStorage : public StorageBase<CardChunk> {
    public:
        ~CardChunkStorage() override = default;
    };
}
