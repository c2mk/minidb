#include "dbEngine.hpp"

#include <filesystem>
#include <stdexcept>

DBEngine::DBEngine() : catalog_(), executor_(catalog_) {}

QueryResult DBEngine::execute(const Statement &stmt)
{
  if (!isOpen_)
  {
    return QueryResult::error(
        "No database is open.");
  }

  return executor_.execute(stmt);
}

void DBEngine::open(const std::string &filename)
{
  if (isOpen_)
  {
    throw std::runtime_error(
        "A database is already open.");
  }

  if (filename.empty())
  {
    throw std::runtime_error(
        "Database filename cannot be empty.");
  }

  // we shouldnt ever partially modify current catalog incase loading fails midway
  Catalog loadedCatalog;

  if (std::filesystem::exists(filename))
  {
    loadedCatalog = persistenceManager_.loadCatalog(filename);
  }
  // executor's reference still remains valid
  catalog_ = std::move(loadedCatalog);

  filename_ = filename;
  isOpen_ = true;
}

void DBEngine::save()
{
  if (!isOpen_)
  {
    throw std::runtime_error(
        "Cannot save: no database is open.");
  }

  persistenceManager_.saveCatalog(
      catalog_,
      filename_);
}

void DBEngine::close()
{
  if (!isOpen_)
  {
    return;
  }

  save();

  isOpen_ = false;
}