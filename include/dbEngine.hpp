#pragma once

#include "catalog.hpp"
#include "executor.hpp"
#include "persistence/persistenceManager.hpp"

#include <string>

class DBEngine
{
public:
  DBEngine();
  void open(const std::string &filename);
  void save();
  void close();

  QueryResult execute(const Statement &stmt);

private:
  Catalog catalog_;
  Executor executor_;
  PersistenceManager persistenceManager_;

  std::string filename_;
  bool isOpen_ = false;
};