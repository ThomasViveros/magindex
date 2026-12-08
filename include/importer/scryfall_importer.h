#pragma once

/** \file scryfall_importer.h \brief Scryfall network importer. */

#include "bulk_metadata.h"
#include "importer_interface.h"
#include "types/set_metadata.h"

namespace magindex::importer {
    /**
     * \brief Scryfall-backed implementation of the import operations.
     *
     * Uses Scryfall set metadata, card search, and bulk-data endpoints. Network
     * and file errors are reported as exceptions. Input data is saved beneath
     * the supplied working directory and parsed later by `ScryfallProcessor`.
     */
    class ScryfallImporter : ImporterBase {
    public:
        /** \brief Initialize the shared libcurl runtime if necessary. */
        ScryfallImporter();

        /** \copydoc ImporterBase::ImportCardsForUpdate */
        ImportResult
        ImportCardsForUpdate(const std::filesystem::path& directory,
            const std::map<std::string, std::uint64_t>& TrackedSets) override;

        /** \copydoc ImporterBase::ImportCardsForSetPatch */
        ImportResult ImportCardsForSetPatch(const std::vector<std::string>& Sets, const std::filesystem::path& Directory) override;

        /** \copydoc ImporterBase::ImportCardForPatch */
        ImportResult ImportCardForPatch(const std::filesystem::path &directory, const std::string& oracleId) override;

    private:
        BulkMetadata GetBulkMetadata();

        void GetSetMetadata(std::vector<SetMetadata> &OUTMetadata);

        /**
        * Downloads the actual card data (zipped). The data will still have to be
        * processed.
        *
        * @param url The api url that we will try to download from
        * @param outputPath The directory to download the file to
        */
        void GetBulkData(const std::string &url, const std::filesystem::path &outputPath);
    };
}
