#include "storage/diskManager.hpp"
#include <stdexcept>

DiskManager::DiskManager(const std::filesystem::path &path)
{
  // Create the file if it doesn't exist.
  if (!std::filesystem::exists(path))
  {
    std::ofstream createFile{path, std::ios::binary | std::ios::out | std::ios::app};

    if (!createFile)
    {
      throw std::runtime_error("Failed to create database file.");
    }
  }

  // Open the database file for binary reading and writing.
  file_.open(path, std::ios::in | std::ios::out | std::ios::binary);

  if (!file_.is_open())
  {
    throw std::runtime_error("Failed to open database file.");
  }

  // Determine the existing file size.
  const auto fileSize = std::filesystem::file_size(path);

  // A valid database file must contain complete pages.
  if (fileSize % PAGE_SIZE != 0)
  {
    throw std::runtime_error("Database file is not page aligned.");
  }

  // Each complete page represents one allocated PageId.
  const auto pageCount = fileSize / PAGE_SIZE;

  if (pageCount > INVALID_PAGE_ID)
  {
    throw std::runtime_error("Database file contains too many pages.");
  }

  nextPageId_ = static_cast<PageId>(pageCount);
}

PageId DiskManager::allocatePage()
{
  if (nextPageId_ == INVALID_PAGE_ID)
  {
    throw std::runtime_error("No new pages can be allocated.");
  }

  const PageId pageId = nextPageId_;

  Page page{};

  writePageData(pageId, page);
  flush();

  ++nextPageId_;

  return pageId;
}

void DiskManager::writePageData(PageId pageId, const Page &page)
{
  const std::streamoff offset = static_cast<std::streamoff>(pageId) * PAGE_SIZE;

  file_.seekp(offset, std::ios::beg);

  if (!file_)
  {
    throw std::runtime_error("Failed to seek to page " + std::to_string(pageId));
  }

  file_.write(reinterpret_cast<const char *>(page.data_.data()), PAGE_SIZE);

  if (!file_)
  {
    throw std::runtime_error("Failed to write to database file.");
  }
}

void DiskManager::checkPageId(PageId pageId) const
{
  if (pageId >= nextPageId_)
  {
    throw std::out_of_range("Page " + std::to_string(pageId) + " is not allocated.");
  }
}

void DiskManager::writePage(PageId pageId, const Page &page)
{
  checkPageId(pageId);
  writePageData(pageId, page);
}

void DiskManager::readPage(PageId pageId, Page &page)
{
  checkPageId(pageId);

  const std::streamoff offset = static_cast<std::streamoff>(pageId) * PAGE_SIZE;
  file_.seekg(offset, std::ios::beg);

  if (!file_)
  {
    throw std::runtime_error("Failed to seek to page " + std::to_string(pageId));
  }

  Page temp{};
  file_.read(reinterpret_cast<char *>(temp.data_.data()), PAGE_SIZE);

  if (!file_)
  {
    throw std::runtime_error("Failed to read from database file.");
  }

  page = temp;
}

void DiskManager::flush()
{
  file_.flush();
  if (!file_)
  {
    throw std::runtime_error("Failed to flush database file.");
  }
}