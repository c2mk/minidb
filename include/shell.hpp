#pragma once

class DBEngine;

class Shell
{
public:
  explicit Shell(DBEngine &engine);

  void run();

private:
  DBEngine &engine_;
};