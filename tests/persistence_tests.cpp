#include "catalog.hpp"
#include "persistence/persistenceManager.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

namespace
{
  // Test files should clean themselves up.
  //
  // This small RAII object owns the responsibility for deleting
  // the temporary database file when the test ends.
  //
  // Even if an ASSERT_* causes the test function to return early,
  // this object's destructor still runs.

  class TemporaryFile
  {
  public:
    explicit TemporaryFile(
        std::filesystem::path path)
        : path_(std::move(path))
    {
      // Remove an old leftover file if a previous test/process
      // terminated unexpectedly.
      std::error_code error;
      std::filesystem::remove(path_, error);
    }

    ~TemporaryFile()
    {
      std::error_code error;
      std::filesystem::remove(path_, error);
    }

    const std::filesystem::path &path() const
    {
      return path_;
    }

  private:
    std::filesystem::path path_;
  };

  void expectSchemasEqual(
      const Schema &expected,
      const Schema &actual)
  {
    ASSERT_EQ(
        expected.size(),
        actual.size());

    for (std::size_t i = 0;
         i < expected.size();
         ++i)
    {
      EXPECT_EQ(
          expected[i].name,
          actual[i].name);

      EXPECT_EQ(
          expected[i].type,
          actual[i].type);

      EXPECT_EQ(
          expected[i].isPrimaryKey,
          actual[i].isPrimaryKey);

      EXPECT_EQ(
          expected[i].isNotNull,
          actual[i].isNotNull);
    }
  }

  void expectRowsEqual(
      const std::vector<Row> &expected,
      const std::vector<Row> &actual)
  {
    ASSERT_EQ(
        expected.size(),
        actual.size());

    for (std::size_t rowIndex = 0;
         rowIndex < expected.size();
         ++rowIndex)
    {
      ASSERT_EQ(
          expected[rowIndex].size(),
          actual[rowIndex].size());

      for (std::size_t valueIndex = 0;
           valueIndex < expected[rowIndex].size();
           ++valueIndex)
      {
        EXPECT_EQ(
            expected[rowIndex][valueIndex],
            actual[rowIndex][valueIndex]);
      }
    }
  }

  void expectTablesEqual(
      const TableHeap &expected,
      const TableHeap &actual)
  {
    expectSchemasEqual(
        expected.schema(),
        actual.schema());

    expectRowsEqual(
        expected.rows(),
        actual.rows());
  }
}

TEST(PersistenceTest, PreservesCatalogAcrossSaveAndLoad)
{
  PersistenceManager persistence;

  // temp_directory_path() gives us the operating system's temporary
  // directory instead of depending on something such as db_data/
  // already existing inside the repository.
  TemporaryFile databaseFile{
      std::filesystem::temp_directory_path() /
      "minidb_persistence_test.bin"};

  Catalog original;

  Schema schema{
      {
          .name = "id",
          .type = DataType::Int,
          .isPrimaryKey = true,
          .isNotNull = true,
      },
      {
          .name = "name",
          .type = DataType::Text,
          .isPrimaryKey = false,
          .isNotNull = true,
      },
      {
          .name = "age",
          .type = DataType::Int,
          .isPrimaryKey = false,
          .isNotNull = false,
      }};

  original.createTable(
      "users",
      schema);

  TableHeap &users =
      original.getTable("users");

  users.insertRow(
      {
          DbInt{1},
          std::string{"Alice"},
          DbInt{20},
      });

  users.insertRow(
      {
          DbInt{2},
          std::string{"Bob"},
          std::monostate{},
      });

  users.insertRow(
      {
          DbInt{-5},
          std::string{""},
          DbInt{-100},
      });

  persistence.saveCatalog(
      original,
      databaseFile.path().string());

  Catalog loaded =
      persistence.loadCatalog(
          databaseFile.path().string());

  ASSERT_EQ(
      original.tableNames().size(),
      loaded.tableNames().size());

  for (const std::string &tableName :
       original.tableNames())
  {
    ASSERT_TRUE(
        loaded.tableExists(tableName));

    expectTablesEqual(
        original.getTable(tableName),
        loaded.getTable(tableName));
  }
}

TEST(PersistenceTest, PreservesMultipleTables)
{
  PersistenceManager persistence;

  TemporaryFile databaseFile{
      std::filesystem::temp_directory_path() /
      "minidb_multiple_tables_test.bin"};

  Catalog original;

  original.createTable(
      "users",
      Schema{
          {"id", DataType::Int},
          {"name", DataType::Text},
      });

  original.createTable(
      "products",
      Schema{
          {"id", DataType::Int},
          {"price", DataType::Int},
      });

  original.getTable("users")
      .insertRow(
          {
              DbInt{1},
              std::string{"Alice"},
          });

  original.getTable("products")
      .insertRow(
          {
              DbInt{10},
              DbInt{500},
          });

  persistence.saveCatalog(
      original,
      databaseFile.path().string());

  Catalog loaded =
      persistence.loadCatalog(
          databaseFile.path().string());

  ASSERT_TRUE(
      loaded.tableExists("users"));

  ASSERT_TRUE(
      loaded.tableExists("products"));

  ASSERT_EQ(
      loaded.getTable("users").rows().size(),
      1);

  ASSERT_EQ(
      loaded.getTable("products").rows().size(),
      1);

  EXPECT_EQ(
      std::get<std::string>(
          loaded.getTable("users")
              .rows()[0][1]),
      "Alice");

  EXPECT_EQ(
      std::get<DbInt>(
          loaded.getTable("products")
              .rows()[0][1]),
      DbInt{500});
}