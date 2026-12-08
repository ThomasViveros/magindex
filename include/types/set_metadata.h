#pragma once

/** \file set_metadata.h \brief Source-facing Scryfall set metadata. */
#include <string>
#include <chrono>
#include <cstdint>

/**
 * \brief Scryfall set metadata used while selecting and preparing imports.
 *
 * This is the source-facing metadata shape. The database stores the smaller
 * `magindex::types::OracleSet` model alongside printing records.
 */
struct SetMetadata {
    std::string id; ///< Scryfall set ID.
    std::string code; ///< Set code.
    std::string name; ///< Human-readable set name.
    std::string uri; ///< Scryfall API URI for this set.
    std::string scryfallUri; ///< Scryfall web page URI.
    std::string searchUri; ///< Scryfall card-search URI for this set.
    std::chrono::year_month_day releasedAt; ///< Release date when available.
    std::string setType; ///< Scryfall set type.
    std::uint64_t cardCount; ///< Number of card objects currently listed in the set.
    std::string parentSetCode; ///< Parent set code, when present.
    bool bDigital = false; ///< Whether the set is digital-only.
    bool bNonfoilOnly = false; ///< Whether cards are available only in nonfoil.
    bool bFoilOnly = false; ///< Whether cards are available only in foil.
    std::string iconSvgUri; ///< Set-symbol SVG URI.
};
