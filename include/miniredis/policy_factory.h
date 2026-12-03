#pragma once

/// @file
/// @brief Creation of eviction policies by name.

#include "miniredis/eviction_policy.h"

#include <memory>
#include <string>

namespace miniredis {

/// @brief Creates an eviction policy.
/// @param name "lru" or "lfu", case-insensitive.
/// @return The new policy.
/// @throws std::invalid_argument for unknown names.
std::unique_ptr<EvictionPolicy> makeEvictionPolicy(const std::string& name);

}  // namespace miniredis
