#pragma once

/** \file card.h \brief Combined card and face source model. */

#include <chrono>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "types/color.h"

namespace magindex::types {
    struct TreatmentTags {
        std::vector<std::string> PromoTypes;
        std::vector<std::string> FrameEffects;
    };
    /**
     * \brief Face-level source data in the combined `Card` representation.
     *
     * This source-facing structure preserves gameplay and print attributes
     * that belong to one face of a multi-face card.
     */
    struct CardFace {
        std::string Name; ///< Face name.
        std::uint8_t Ordinal = 0; ///< Zero-based face order; lower values are more dominant.
        std::string OracleId; ///< Face Oracle ID when provided by the source.
        std::string Artist; ///< Face artist, when available.
        std::string ArtistId; ///< Face artist ID, when available.
        float Cmc = 0; ///< Face converted mana cost / mana value.
        Colors Colors = NA; ///< Face color mask.
        std::set<std::string> SuperTypes; ///< Face supertypes.
        std::set<std::string> SubTypes; ///< Face subtypes.
        std::string ManaCost; ///< Face mana cost.
        std::string Defense; ///< Face defense value, if applicable.
        std::string Power; ///< Face power, if applicable.
        std::string Toughness; ///< Face toughness, if applicable.
        std::string Loyalty; ///< Face loyalty, if applicable.
        std::string TypeLine; ///< Complete face type line.
        std::string SmallImageURI; ///< Small image URI, when available.
        std::string NormalImageURI; ///< Normal image URI, when available.
    };

    /**
     * \brief Combined card source record containing Oracle and printing fields.
     *
     * The current processor maps Scryfall JSONL directly to `OracleCard` and
     * `Printing`. This structure is retained for consumers that need a single
     * flattened card record and for \ref FormatCard.
     */
    struct Card {
        std::string id; ///< Scryfall printing ID.
        std::string OracleId; ///< Oracle ID when the source provides one.
        std::string Language; ///< Printing language code.
        std::string Layout; ///< Scryfall layout identifier.


        std::vector<CardFace> CardFaces; ///< Face data for multi-face cards.
        float cmc = 0.0F; ///< Converted mana cost / mana value.
        Colors ColorIdentity = NA; ///< Color identity mask.
        Colors Colors = NA; ///< Card color mask.
        std::string Power; ///< Power when applicable.
        std::string Toughness; ///< Toughness when applicable.
        std::string Defense; ///< Battle defense when applicable.
        std::string Loyalty; ///< Planeswalker loyalty when applicable.
        std::string ManaCost; ///< Mana cost in Scryfall notation.
        std::string Typeline; ///< Complete card type line.
        std::vector<std::string> Keywords; ///< Oracle keywords.
        std::map<std::string, std::string> Legalities; ///< Format name to legality status.
        std::string Name; ///< Card name.
        std::string OracleText; ///< Oracle rules text.
        std::set<std::string> SuperTypes; ///< Supertypes parsed from the type line.
        std::set<std::string> SubTypes; ///< Subtypes parsed from the type line.


        std::string Artist; ///< Printing artist, when available.
        std::vector<std::string> ArtistIds; ///< Printing artist IDs.
        std::string BorderColor; ///< Border treatment.
        std::string CollectorNumber; ///< Collector number within the set.
        bool bDigital = false; ///< Whether the printing is digital-only.
        std::vector<std::string> Finishes; ///< Available finishes.
        std::string FlavorName; ///< Alternate flavor name, when present.
        std::string Frame; ///< Frame treatment identifier.
        std::vector<std::string> FrameEffects; ///< Frame effects.
        std::set<std::string> PromoTypes; ///< Promotional categories.
        bool bFullArt = false; ///< Whether the printing is full-art.
        std::string SmallImageURI; ///< Small image URI.
        std::string NormalImageURI; ///< Normal image URI.
        bool bOversized = false; ///< Whether the physical card is oversized.
        bool bPromo = false; ///< Whether the printing is promotional.
        std::string Rarity; ///< Scryfall rarity string.
        std::chrono::year_month_day ReleasedAt; ///< Set release date.
        bool bReprint = false; ///< Whether this printing is a reprint.
        std::string SetId; ///< Scryfall set ID.
        std::string SetCode; ///< Set code.
        std::string SetName; ///< Human-readable set name.
        std::string SetType; ///< Scryfall set type.
        bool bTextless = false; ///< Whether the printing has no rules text.
    };
}
