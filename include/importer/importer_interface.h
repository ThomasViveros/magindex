#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <variant>

#include "types/set_metadata.h"
#include "types/update_type.h"

/** \file importer_interface.h \brief Import result types and source interface. */
namespace magindex::importer {

    /** \brief Marker returned when the source has no card changes to apply. */
    struct NoUpdate {};

    /** \brief Describes a set patch import. */
    struct PatchSets {
        /**
         * Set codes or IDs to retain when processing a full bulk file. An absent
         * or empty list means the imported file should not be filtered by set.
         */
        std::optional<std::vector<std::string>> SetsToPatchFromBulkFile;
    };
    /** \brief Marker for replacing the printings of one or more Oracle cards. */
    struct PatchCards {};
    /** \brief Marker for replacing the full local card and set dataset. */
    struct TotalReset {};

    /**
     * \brief Result of an import operation.
     *
     * The update type and payload identify how the processor and storage layer
     * must interpret the imported file. `NoUpdate` has no file path; other
     * results refer to a downloaded or generated source file.
     */
    class ImportResult {
    public:
        using Payload = std::variant<NoUpdate, PatchSets, PatchCards, TotalReset>;

        ImportResult() = delete;

        explicit ImportResult(NoUpdate, std::vector<SetMetadata> sets = {})
            : updateType_(UpdateType::None), payload_(NoUpdate{}), sets_(std::move(sets)) {}

        ImportResult(std::filesystem::path path, PatchSets patch, std::vector<SetMetadata> sets = {})
            : updateType_(UpdateType::PatchSets), installFilePath_(std::move(path)),
              payload_(std::move(patch)), sets_(std::move(sets)) {}

        ImportResult(std::filesystem::path path, PatchCards patch, std::vector<SetMetadata> sets = {})
            : updateType_(UpdateType::PatchCards), installFilePath_(std::move(path)),
              payload_(std::move(patch)), sets_(std::move(sets)) {}

        ImportResult(std::filesystem::path path, TotalReset reset, std::vector<SetMetadata> sets = {})
            : updateType_(UpdateType::TotalReset), installFilePath_(std::move(path)),
              payload_(std::move(reset)), sets_(std::move(sets)) {}

        /**
         * \brief Get the storage update strategy associated with this result.
         * \return Update type selected by the importer.
         */
        [[nodiscard]] UpdateType Type() const noexcept { return updateType_; }
        /**
         * \brief Get the imported file path, or an empty path for `NoUpdate`.
         * \return Path to the import file.
         */
        [[nodiscard]] const std::filesystem::path& InstallFilePath() const noexcept { return installFilePath_; }
        /**
         * \brief Get the strategy-specific payload.
         * \return Patch details for this import result.
         */
        [[nodiscard]] const Payload& Data() const noexcept { return payload_; }

        /** \brief Upstream set catalog, including sets without published printings. */
        [[nodiscard]] const std::vector<SetMetadata>& Sets() const noexcept { return sets_; }

    private:
        UpdateType updateType_;
        std::filesystem::path installFilePath_;
        Payload payload_;
        std::vector<SetMetadata> sets_;
    };

    /**
     * \brief Interface for retrieving card data from an upstream source.
     *
     * Implementations write or identify input files in the supplied working
     * directory. They do not parse records into Magindex storage models.
     */
    class ImporterBase {
    public:
        virtual ~ImporterBase() = default;

        /**
         * \brief Prepare data needed to update the tracked database.
         * \param directory Working directory for downloaded and generated files.
         * \param TrackedSets Map from set ID to the local number of stored printings.
         * \return Import instructions and the path to the input file, or `NoUpdate`.
         */
        virtual ImportResult ImportCardsForUpdate(const std::filesystem::path& directory,
                                                  const std::map<std::string, std::uint64_t>& TrackedSets) = 0;

        /**
         * \brief Retrieve card records for the requested sets.
         * \param Sets Scryfall set IDs or set codes.
         * \param Directory Working directory for generated files.
         * \return Instructions describing the downloaded set-patch data.
         */
        virtual ImportResult ImportCardsForSetPatch(const std::vector<std::string>& Sets, const std::filesystem::path& Directory) = 0;

        /**
         * \brief Retrieve printing records for one Oracle card ID.
         * \param directory Working directory for generated files.
         * \param oracleId Oracle ID whose printings should be refreshed.
         * \return Instructions describing the downloaded card-patch data.
         */
        virtual ImportResult ImportCardForPatch(const std::filesystem::path &directory, const std::string& oracleId) = 0;


    };
}
