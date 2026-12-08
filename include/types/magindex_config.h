#pragma once

/** \file magindex_config.h \brief Configuration and synchronization-state model. */
#include <map>
#include <string>
#include <set>
#include <chrono>

/**
 * \brief Configuration and synchronization state for a Magindex integration.
 *
 * This aggregate is a data model only; the current `Context` and C API manage
 * their active database state internally.
 */
struct MagindexConfig {
    std::set<std::string> CardTypesToIgnore; ///< Card categories excluded by an integration.
    std::set<std::string> SetsTypesToIgnore; ///< Set types an integration can exclude in card queries.
    std::map<std::string, uint64_t> TrackedSets; ///< Set ID to locally tracked printing count.
    std::chrono::sys_time<std::chrono::days> LastUpdated; ///< Date of the last integration update.
};
