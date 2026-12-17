#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

inline constexpr std::uint16_t PAGE_SIZE = 4096;

// Logical page number inside the database file.
using PageId = std::uint32_t;

inline constexpr PageId INVALID_PAGE_ID = std::numeric_limits<PageId>::max();

struct Page
{
  // zero initialize
  std::array<std::byte, PAGE_SIZE> data_{};
};

static_assert(sizeof(Page) == PAGE_SIZE);