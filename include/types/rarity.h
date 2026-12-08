#pragma once

/** \file rarity.h \brief Rarity values supported by card queries. */
#include <cstdint>

namespace magindex::types {
    /** \brief Standard rarity categories currently supported by rarity queries. */
    enum Rarity : uint8_t {
        Common, ///< Common rarity.
        Uncommon, ///< Uncommon rarity.
        Rare, ///< Rare rarity.
        Mythic ///< Mythic rarity.
    };
}
