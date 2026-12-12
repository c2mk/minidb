#include "catalog.hpp"
#include "executor.hpp"
#include "parser/ast.hpp"

#include <gtest/gtest.h>

#include <string>

namespace
{
  // These helper functions are private to this .cpp file because they
  // live inside an anonymous namespace.
  //
  // We are NOT creating some reusable production abstraction.
  // They merely remove repetitive test setup.

  CreateTableStatement makeUsersTable()
  {
    return CreateTableStatement{
        .table = "users",
        .columns = {
            {
                .name = "id",
                .type = "INT",
                .isPrimaryKey = true,
                .isNotNull = true,
            },
            {
                .name = "name",
                .type = "TEXT",
                .isPrimaryKey = false,
                .isNotNull = true,
            },
        }};
  }

  InsertStatement makeUser(
      int id,
      std::string name)
  {
    return InsertStatement{
        .table = "users",
        .values = {
            IntLiteral{id},
            StringLiteral{std::move(name)},
        }};
  }
}

TEST(ExecutorTest, CreatesTableAndInsertsRow)
{
  Catalog catalog;
  Executor executor(catalog);

  QueryResult createResult =
      executor.execute(makeUsersTable());

  ASSERT_TRUE(createResult.success);

  QueryResult insertResult =
      executor.execute(
          makeUser(1, "Alice"));

  ASSERT_TRUE(insertResult.success);

  // We inspect the Catalog directly here because this test is checking
  // that Executor actually changed database state.
  ASSERT_TRUE(catalog.tableExists("users"));

  const TableHeap &users =
      catalog.getTable("users");

  ASSERT_EQ(users.rows().size(), 1);

  EXPECT_EQ(
      std::get<DbInt>(users.rows()[0][0]),
      DbInt{1});

  EXPECT_EQ(
      std::get<std::string>(users.rows()[0][1]),
      "Alice");
}

TEST(ExecutorTest, SelectsInsertedRows)
{
  Catalog catalog;
  Executor executor(catalog);

  ASSERT_TRUE(
      executor.execute(makeUsersTable()).success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(1, "Alice"))
          .success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(2, "Bob"))
          .success);

  SelectStatement select{
      .columns = {"*"},
      .table = "users"};

  QueryResult result =
      executor.execute(select);

  ASSERT_TRUE(result.success);

  ASSERT_EQ(result.columnNames.size(), 2);
  EXPECT_EQ(result.columnNames[0], "id");
  EXPECT_EQ(result.columnNames[1], "name");

  ASSERT_EQ(result.rows.size(), 2);

  EXPECT_EQ(
      std::get<DbInt>(result.rows[0][0]),
      DbInt{1});

  EXPECT_EQ(
      std::get<std::string>(result.rows[0][1]),
      "Alice");

  EXPECT_EQ(
      std::get<DbInt>(result.rows[1][0]),
      DbInt{2});

  EXPECT_EQ(
      std::get<std::string>(result.rows[1][1]),
      "Bob");
}

TEST(ExecutorTest, SelectsRowsMatchingWhereCondition)
{
  Catalog catalog;
  Executor executor(catalog);

  ASSERT_TRUE(
      executor.execute(makeUsersTable()).success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(1, "Alice"))
          .success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(2, "Bob"))
          .success);

  SelectStatement select{
      .columns = {"name"},
      .table = "users",
      .where = BinaryExp{
          .left = Column{"id"},
          .op = "=",
          .right = IntLiteral{2},
      }};

  QueryResult result =
      executor.execute(select);

  ASSERT_TRUE(result.success);

  ASSERT_EQ(result.columnNames.size(), 1);
  EXPECT_EQ(result.columnNames[0], "name");

  ASSERT_EQ(result.rows.size(), 1);
  ASSERT_EQ(result.rows[0].size(), 1);

  EXPECT_EQ(
      std::get<std::string>(result.rows[0][0]),
      "Bob");
}

TEST(ExecutorTest, RejectsDuplicatePrimaryKey)
{
  Catalog catalog;
  Executor executor(catalog);

  ASSERT_TRUE(
      executor.execute(makeUsersTable()).success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(1, "Alice"))
          .success);

  QueryResult duplicateResult =
      executor.execute(
          makeUser(1, "Bob"));

  // Important:
  //
  // Executor catches internal exceptions and converts them to
  // QueryResult::error().
  //
  // Therefore this is NOT an EXPECT_THROW test.
  EXPECT_FALSE(duplicateResult.success);

  // Checking the whole exact string would make the test unnecessarily
  // brittle. We only care that the error still identifies the
  // primary-key problem.
  EXPECT_NE(
      duplicateResult.message.find("Duplicate primary key"),
      std::string::npos);

  // Failed insertion must not mutate the table.
  EXPECT_EQ(
      catalog.getTable("users").rows().size(),
      1);
}

TEST(ExecutorTest, RejectsNullForNotNullColumn)
{
  Catalog catalog;
  Executor executor(catalog);

  ASSERT_TRUE(
      executor.execute(makeUsersTable()).success);

  InsertStatement insert{
      .table = "users",
      .values = {
          IntLiteral{1},
          NullLiteral{},
      }};

  QueryResult result =
      executor.execute(insert);

  EXPECT_FALSE(result.success);

  EXPECT_NE(
      result.message.find("cannot be NULL"),
      std::string::npos);

  EXPECT_TRUE(
      catalog.getTable("users").rows().empty());
}

TEST(ExecutorTest, DeletesRowsMatchingWhereCondition)
{
  Catalog catalog;
  Executor executor(catalog);

  ASSERT_TRUE(
      executor.execute(makeUsersTable()).success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(1, "Alice"))
          .success);

  ASSERT_TRUE(
      executor.execute(
                  makeUser(2, "Bob"))
          .success);

  DeleteStatement deleteStatement{
      .table = "users",
      .where = BinaryExp{
          .left = Column{"id"},
          .op = "=",
          .right = IntLiteral{1},
      }};

  QueryResult deleteResult =
      executor.execute(deleteStatement);

  ASSERT_TRUE(deleteResult.success);

  const TableHeap &users =
      catalog.getTable("users");

  ASSERT_EQ(users.rows().size(), 1);

  EXPECT_EQ(
      std::get<DbInt>(users.rows()[0][0]),
      DbInt{2});

  EXPECT_EQ(
      std::get<std::string>(users.rows()[0][1]),
      "Bob");
}

TEST(ExecutorTest, RejectsWrongValueType)
{
  Catalog catalog;
  Executor executor(catalog);

  ASSERT_TRUE(
      executor.execute(makeUsersTable()).success);

  InsertStatement insert{
      .table = "users",
      .values = {
          StringLiteral{"not-an-integer"},
          StringLiteral{"Alice"},
      }};

  QueryResult result =
      executor.execute(insert);

  EXPECT_FALSE(result.success);

  EXPECT_NE(
      result.message.find("Type mismatch"),
      std::string::npos);

  EXPECT_TRUE(
      catalog.getTable("users").rows().empty());
}