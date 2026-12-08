#pragma once

/** \file scryfall_processor.h \brief Scryfall JSONL-to-model processor. */

#include <map>
#include <set>

#include "processor_interface.h"
#include "types/oracle_card.h"

namespace magindex::processor {
    /**
     * \brief Converts Scryfall JSONL records into Magindex card models.
     *
     * Accepts plain JSONL and gzip-compressed JSONL. Malformed records and I/O
     * failures throw `std::runtime_error`; parse errors include the source path
     * and line number when available.
     */
    class ScryfallProcessor : public ProcessorBase {
    public:
        /** \copydoc ProcessorBase::Process */
        void Process(const std::filesystem::path& file,
            const std::set<std::string>& targetSets,
            std::map<std::string, types::OracleCard>& OUTCards,
            std::map<std::string, types::OracleSet>& OUTSets) override;

        /**
         * \brief Parse card-patch data without collecting set records.
         * \param file Plain or gzip-compressed Scryfall JSONL file.
         * \param OUTCards Receives parsed Oracle cards keyed by Oracle ID.
         */
        void ProcessCardsPatch(
            const std::filesystem::path &file,
            std::map<std::string, types::OracleCard>& OUTCards);

        /**
         * \brief Parse set-patch data, optionally filtering a bulk file by set.
         * \param file Plain or gzip-compressed Scryfall JSONL file.
         * \param OUTCards Receives parsed Oracle cards keyed by Oracle ID.
         * \param OUTSets Receives set metadata represented in the parsed records.
         * \param setsToPatchFromBulkFile Optional set IDs or codes to retain.
         */
        void ProcessSetsPatch(
            const std::filesystem::path &file,
            std::map<std::string, types::OracleCard>& OUTCards,
            std::map<std::string, types::OracleSet>& OUTSets,
            const std::set<std::string>& setsToPatchFromBulkFile = {});

        /**
         * \brief Parse an entire data file for a total database reset.
         * \param file Plain or gzip-compressed Scryfall JSONL file.
         * \param OUTCards Receives all parsed Oracle cards.
         * \param OUTSets Receives all represented set metadata.
         */
        void ProcessTotalReset(const std::filesystem::path &file,
                               std::map<std::string, types::OracleCard>& OUTCards,
                               std::map<std::string, types::OracleSet>& OUTSets);

    private:
        void ReadFile(const std::filesystem::path& file,
                      const std::set<std::string>& targetSets,
                      bool filterSets,
                      bool collectSets,
                      std::map<std::string, types::OracleCard>& OUTCards,
                      std::map<std::string, types::OracleSet>& OUTSets);

    };
}
