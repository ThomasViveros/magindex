#pragma once

/** \file oracle_card.h \brief Oracle-card, face, printing, set, and page models. */

#include <chrono>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "types/color.h"

namespace magindex::types {
    /**
     * \brief Gameplay information for one face of an Oracle card.
     *
     * Face ordinals are zero-based and follow the source card's face order.
     */
    struct OracleFace {
        std::string OracleId; ///< Face-level Oracle ID when supplied; current SQLite queries do not preserve it.
        std::uint8_t Ordinal = 0; ///< Zero-based position in the card's face list.
        std::string Name; ///< Face name.
        float Cmc = 0.0F; ///< Converted mana cost / mana value for the face.
        Colors Colors = NA; ///< Face color bitmask.
        std::set<std::string> SuperTypes; ///< Supertypes parsed from the face type line.
        std::set<std::string> SubTypes; ///< Subtypes parsed from the face type line.
        std::string ManaCost; ///< Mana cost in Scryfall symbol notation.
        std::string Defense; ///< Battle defense value, if applicable.
        std::string Power; ///< Power value, if applicable.
        std::string Toughness; ///< Toughness value, if applicable.
        std::string Loyalty; ///< Planeswalker loyalty value, if applicable.
        std::string TypeLine; ///< Complete face type line.
    };

    /**
     * \brief Printing-specific display information for one card face.
     *
     * This record is associated with a printing rather than shared Oracle data.
     */
    struct PrintingFace {
        std::uint8_t Ordinal = 0; ///< Zero-based position in the printing's face list.
        std::string Name; ///< Printed face name.
        std::string Artist; ///< Illustrator for this face, when available.
        std::string ArtistId; ///< Scryfall artist ID, when available.
        std::string SmallImageURI; ///< Small image URI for this face, when available.
        std::string NormalImageURI; ///< Normal image URI for this face, when available.
    };

    /**
     * \brief One Scryfall printing of an Oracle card.
     *
     * Printing fields describe a particular card object, language, set, and
     * treatment. A card may have multiple printings.
     */
    struct Printing {
        std::string Id; ///< Scryfall ID of this printing.
        std::string Language; ///< Language code.
        std::string CollectorNumber; ///< Collector number within the set.
        std::string FlavorName; ///< Alternate flavor name, when present.
        std::string Artist; ///< Primary artist name, when present.
        std::vector<std::string> ArtistIds; ///< Scryfall artist IDs.
        std::string BorderColor; ///< Border treatment value.
        bool Digital = false; ///< Whether the printing is digital-only.
        std::vector<std::string> Finishes; ///< Available finishes such as foil or nonfoil.
        std::string Frame; ///< Frame treatment identifier.
        std::vector<std::string> FrameEffects; ///< Frame effects applied to this printing.
        std::vector<std::string> PromoTypes; ///< Promotional categories.
        bool FullArt = false; ///< Whether the artwork is full-art.
        std::string SmallImageURI; ///< Small card image URI, when available.
        std::string NormalImageURI; ///< Normal card image URI, when available.
        bool Oversized = false; ///< Whether the physical card is oversized.
        bool Promo = false; ///< Whether the printing is promotional.
        std::string Rarity; ///< Scryfall rarity string.
        bool Reprint = false; ///< Whether this printing is a reprint.
        std::string SetId; ///< Scryfall ID of the set containing this printing.
        std::string SetCode; ///< Set code.
        std::string SetName; ///< Human-readable set name.
        std::string SetType; ///< Scryfall set type.
        bool Textless = false; ///< Whether the card is printed without rules text.
        std::vector<PrintingFace> Faces; ///< Printing-specific data for each face.
        std::string SetIconSvgUri; ///< SVG URI for the set symbol, when available.
    };

    /**
     * \brief Oracle-level card data and the printings selected for a query.
     *
     * Query results contain one `OracleCard` per distinct Oracle ID. Set and
     * rarity filters may limit the `Printings` vector without changing the
     * card-level match.
     */
    struct OracleCard {
        std::string OracleId; ///< Stable Scryfall Oracle ID.
        std::string Name; ///< Oracle card name.
        std::string Layout; ///< Scryfall layout identifier.
        float Cmc = 0.0F; ///< Converted mana cost / mana value.
        Colors ColorIdentity = NA; ///< Color identity bitmask.
        Colors Colors = NA; ///< Card color bitmask.
        std::string Power; ///< Power value when the card has one.
        std::string Toughness; ///< Toughness value when the card has one.
        std::string Defense; ///< Battle defense value when applicable.
        std::string Loyalty; ///< Planeswalker loyalty value when applicable.
        std::string ManaCost; ///< Mana cost in Scryfall symbol notation.
        std::string TypeLine; ///< Complete Oracle type line.
        std::vector<std::string> Keywords; ///< Oracle keywords.
        std::map<std::string, std::string> Legalities; ///< Format name to Scryfall legality string.
        std::string OracleText; ///< Oracle rules text.
        std::set<std::string> SuperTypes; ///< Supertypes parsed from the type line.
        std::set<std::string> SubTypes; ///< Subtypes parsed from the type line.
        std::vector<OracleFace> Faces; ///< Face-level Oracle data.
        std::vector<Printing> Printings; ///< Printings included in this result.
    };

    /** \brief Compact set metadata stored with printing data. */
    struct OracleSet {
        OracleSet() = default;
        /**
         * \brief Construct set metadata.
         * \param InId Scryfall set ID.
         * \param InCode Set code.
         * \param InName Human-readable set name.
         * \param InReleasedAt Release date.
         * \param InType Scryfall set type.
         */
        OracleSet(const std::string& InId, const std::string& InCode, const std::string& InName, const std::chrono::year_month_day& InReleasedAt, const std::string& InType) :
        Id(InId), Code(InCode), Name(InName), ReleasedAt(InReleasedAt), Type(InType) {}
        std::string Id; ///< Scryfall set ID.
        std::string Code; ///< Set code.
        std::string Name; ///< Human-readable set name.
        std::chrono::year_month_day ReleasedAt; ///< Release date.
        std::string Type; ///< Scryfall set type.
        std::uint64_t PrintingCount = 0; ///< Number of printings stored locally for this set.
        std::string IconSvgUri; ///< SVG URI for the set symbol, when available.
    };

    /** \brief Zero-based offset and maximum result count for a query. */
    struct PageRequest {
        std::uint64_t Offset = 0; ///< Zero-based offset into the ordered matching cards.
        std::uint32_t Limit = 50; ///< Number of cards requested; SQLite storage caps this at 1000.
    };

    /**
     * \brief A page of distinct Oracle cards matching a query.
     *
     * `TotalCards` is measured before pagination. `Cards` contains at most the
     * requested limit, and each card contains the printings selected by the query.
     */
    struct QueryPage {
        std::vector<OracleCard> Cards; ///< Cards in this page.
        std::uint64_t TotalCards = 0; ///< Distinct matching card count before pagination.
        PageRequest Page; ///< Effective page request.

        /**
         * \brief Return whether another page exists after this one.
         * \return `true` when more matching cards remain.
         */
        [[nodiscard]] bool HasMore() const noexcept {
            return Page.Offset < TotalCards && Cards.size() < TotalCards - Page.Offset;
        }
    };
}
