#pragma once

#include "storage/page.hpp"

#include <filesystem>
#include <fstream>

class DiskManager
{
public:
  explicit DiskManager(const std::filesystem::path &path);

  PageId allocatePage();

  void readPage(PageId pageId, Page &page);
  void writePage(PageId pageId, const Page &page);

  void flush();

private:
  std::fstream file_;
  // safe default, cost of this initialization is microscopic compared to querying file size that we will do
  PageId nextPageId_{0};

  void checkPageId(PageId pageId) const;

  // writePageData() doesn't need to know whether we are allocating a page or updating an existing one.
  void writePageData(PageId, const Page &page);
};