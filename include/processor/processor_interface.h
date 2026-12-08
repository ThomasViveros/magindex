#pragma once

/** \file processor_interface.h \brief Source-data processing interface. */

#include <filesystem>
#include "types/oracle_card.h"

namespace magindex::processor {
    /**
     * \brief Interface for converting source files into Magindex model values.
     *
     * The input path is interpreted by the concrete processor. Implementations
     * add parsed Oracle cards and sets to the supplied output maps.
     */
    class ProcessorBase {
    public:
        ProcessorBase() = default;

        virtual ~ProcessorBase() = default;

        /**
         * \brief Process source data into Oracle-card and set records.
         * \param path Input file or processor-specific source path.
         * \param targetSets Optional set IDs or codes to include. Empty means no set filter.
         * \param OUTCards Receives cards keyed by Oracle ID.
         * \param OUTSets Receives sets represented by the processed cards.
         */
        virtual void Process(const std::filesystem::path& path, const std::set<std::string>& targetSets, std::map<std::string, types::OracleCard>& OUTCards, std::map<std::string, types::OracleSet>& OUTSets) =
        0;
    };
}
