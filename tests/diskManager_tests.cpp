#include "storage/diskManager.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

class DiskManagerTest : public ::testing::Test
{
protected:
  std::filesystem::path directory_;
  std::filesystem::path path_;

  void SetUp() override
  {
    const auto tempDir = std::filesystem::temp_directory_path();

    for (std::size_t i = 0;; ++i)
    {
      const auto candidate =
          tempDir / ("minidb_test_" + std::to_string(i));

      if (std::filesystem::create_directory(candidate))
      {
        directory_ = candidate;
        break;
      }
    }

    path_ = directory_ / "test.db";
  }

  void TearDown() override
  {
    if (directory_.empty())
    {
      return;
    }

    std::error_code ec;

    std::filesystem::remove_all(directory_, ec);

    EXPECT_FALSE(ec) << ec.message();
  }
};

TEST_F(DiskManagerTest, PreservesPagesAcrossReopen)
{
  Page expected1{};
  Page expected2{};

  for (std::size_t i{0}; i < PAGE_SIZE; ++i)
  {
    expected1.data_[i] = static_cast<std::byte>(i % 256);
    expected2.data_[i] = static_cast<std::byte>(255 - (i % 256));
  }

  {
    DiskManager diskManager{path_};

    const PageId pageId1 = diskManager.allocatePage();
    const PageId pageId2 = diskManager.allocatePage();

    ASSERT_EQ(pageId1, 0);
    ASSERT_EQ(pageId2, 1);

    diskManager.writePage(pageId1, expected1);
    diskManager.writePage(pageId2, expected2);

    diskManager.flush();
  }

  {
    DiskManager diskManager{path_};

    Page pageRead1{};
    Page pageRead2{};

    diskManager.readPage(0, pageRead1);
    diskManager.readPage(1, pageRead2);

    EXPECT_EQ(expected1.data_, pageRead1.data_);
    EXPECT_EQ(expected2.data_, pageRead2.data_);

    const PageId pageId3 = diskManager.allocatePage();

    EXPECT_EQ(pageId3, 2);
  }
}

TEST_F(DiskManagerTest, RejectsUnallocatedPages)
{
  DiskManager diskManager{path_};

  const PageId pageId = diskManager.allocatePage();

  ASSERT_EQ(pageId, 0);

  Page page{};

  EXPECT_THROW(
      diskManager.readPage(1, page),
      std::out_of_range);

  EXPECT_THROW(
      diskManager.writePage(1, page),
      std::out_of_range);

  EXPECT_THROW(
      diskManager.readPage(INVALID_PAGE_ID, page),
      std::out_of_range);

  EXPECT_THROW(
      diskManager.writePage(INVALID_PAGE_ID, page),
      std::out_of_range);

  EXPECT_EQ(std::filesystem::file_size(path_), PAGE_SIZE);

  EXPECT_EQ(diskManager.allocatePage(), 1);
}

TEST_F(DiskManagerTest, RejectsIncompletePageFile)
{
  {
    std::ofstream file{path_, std::ios::binary};

    ASSERT_TRUE(file.is_open());

    file.put('A');

    file.close();

    ASSERT_TRUE(file);
  }

  ASSERT_EQ(std::filesystem::file_size(path_), 1);

  EXPECT_THROW(
      DiskManager{path_},
      std::runtime_error);
}