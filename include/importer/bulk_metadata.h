#pragma once

/** \file bulk_metadata.h \brief Scryfall bulk-data response metadata. */

#include <string>
#include <cstdint>

namespace magindex::importer {

    /**
     * \brief Metadata needed to download a Scryfall bulk-data file.
     *
     * The importer currently requests the `default_cards` file. Scryfall returns
     * this metadata from its bulk-data endpoint before the compressed JSONL file
     * is downloaded.
     */
    struct BulkMetadata {
        std::string id; ///< Scryfall bulk-data object ID.
        std::string type; ///< Machine-readable bulk-data type.
        std::string name; ///< Human-readable bulk-data name.
        std::string updated_at; ///< Upstream update timestamp as returned by Scryfall.

        std::string jsonl_download_uri; ///< URI of the compressed JSONL data file.

        std::uint64_t compressed_size = 0; ///< Compressed file size in bytes.
    };

}
