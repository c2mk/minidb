#include "storage/table.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

// TEST(TestSuiteName, TestName)
//
// A TEST is just a normal C++ function that GoogleTest discovers and runs.
//
// Convention:
//   TestSuiteName -> component being tested
//   TestName      -> behavior we expect
//
// Together this test will appear as:
//   TableHeapTest.InsertsRows

TEST(TableHeapTest, InsertsRows)
{
  Schema schema{
      {"id", DataType::Int},
      {"name", DataType::Text}};

  TableHeap table(schema);

  Row row{
      DbInt{1},
      std::string{"Alice"}};

  table.insertRow(std::move(row));

  // ASSERT_* is a fatal assertion.
  //
  // If this fails, GoogleTest stops THIS test immediately.
  // That matters here because accessing rows()[0] would be invalid
  // if the table contained zero rows.
  ASSERT_EQ(table.rows().size(), 1);

  const Row &storedRow = table.rows()[0];

  ASSERT_EQ(storedRow.size(), 2);

  // EXPECT_* is non-fatal.
  //
  // If it fails, GoogleTest records the failure but continues running
  // the rest of this test, allowing us to see multiple problems at once.
  EXPECT_EQ(
      std::get<DbInt>(storedRow[0]),
      DbInt{1});

  EXPECT_EQ(
      std::get<std::string>(storedRow[1]),
      "Alice");
}

TEST(TableHeapTest, PreservesSchema)
{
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
      }};

  TableHeap table(schema);

  const Schema &storedSchema = table.schema();

  ASSERT_EQ(storedSchema.size(), 2);

  EXPECT_EQ(storedSchema[0].name, "id");
  EXPECT_EQ(storedSchema[0].type, DataType::Int);
  EXPECT_TRUE(storedSchema[0].isPrimaryKey);
  EXPECT_TRUE(storedSchema[0].isNotNull);

  EXPECT_EQ(storedSchema[1].name, "name");
  EXPECT_EQ(storedSchema[1].type, DataType::Text);
  EXPECT_FALSE(storedSchema[1].isPrimaryKey);
  EXPECT_TRUE(storedSchema[1].isNotNull);
}

TEST(TableHeapTest, DeletesSelectedRows)
{
  Schema schema{
      {"id", DataType::Int},
      {"name", DataType::Text}};

  TableHeap table(schema);

  table.insertRow(
      {DbInt{1}, std::string{"Alice"}});

  table.insertRow(
      {DbInt{2}, std::string{"Bob"}});

  table.insertRow(
      {DbInt{3}, std::string{"Charlie"}});

  ASSERT_EQ(table.rows().size(), 3);

  // deleteRows() currently works using vector indices.
  //
  // We deliberately test CURRENT behavior here.
  // Later, page-based storage will replace these indices with RIDs.
  const std::size_t deleted =
      table.deleteRows({1});

  EXPECT_EQ(deleted, 1);
  ASSERT_EQ(table.rows().size(), 2);

  EXPECT_EQ(
      std::get<std::string>(table.rows()[0][1]),
      "Alice");

  EXPECT_EQ(
      std::get<std::string>(table.rows()[1][1]),
      "Charlie");
}

TEST(TableHeapTest, DeletesMultipleRowsWithoutIndexShiftErrors)
{
  Schema schema{
      {"id", DataType::Int}};

  TableHeap table(schema);

  table.insertRow({DbInt{1}});
  table.insertRow({DbInt{2}});
  table.insertRow({DbInt{3}});
  table.insertRow({DbInt{4}});

  // deleteRows() erases indices in reverse order internally.
  //
  // If it erased index 1 first and then index 3, the vector would
  // already have shifted and the second index could refer to the
  // wrong element.
  const std::size_t deleted =
      table.deleteRows({1, 3});

  EXPECT_EQ(deleted, 2);
  ASSERT_EQ(table.rows().size(), 2);

  EXPECT_EQ(
      std::get<DbInt>(table.rows()[0][0]),
      DbInt{1});

  EXPECT_EQ(
      std::get<DbInt>(table.rows()[1][0]),
      DbInt{3});
}