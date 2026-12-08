#pragma once

/** \file update_type.h \brief Card-batch replacement strategies. */

#include <cstdint>

/** \brief Replacement strategy used when storing an imported card batch. */
enum class UpdateType : std::uint8_t {
    None, ///< No card changes are required. Set icons may still be refreshed.
    PatchCards, ///< Replace records for the included Oracle cards.
    PatchSets, ///< Replace printings for the included sets.
    TotalReset ///< Replace all cards and sets from a complete data source.
};
