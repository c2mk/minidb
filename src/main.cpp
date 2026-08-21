#include "dbEngine.hpp"
#include "shell.hpp"

#include <iostream>

int main()
{
  std::cout << "DBMS started\n";

  try
  {
    DBEngine engine;

    engine.open("db_data/database.bin");

    Shell shell(engine);
    shell.run();

    engine.close();
  }
  catch (const std::exception &err)
  {
    std::cout << "Fatal error: "
              << err.what()
              << '\n';

    return 1;
  }

  return 0;
}