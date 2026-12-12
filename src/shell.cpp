#include "shell.hpp"

#include "dbEngine.hpp"
#include "parser/tokenizer.hpp"
#include "parser/parser.hpp"

#include <iostream>
#include <string>
#include <variant>

namespace
{
  void printValue(const Value &value)
  {
    if (std::holds_alternative<DbInt>(value))
    {
      std::cout << std::get<DbInt>(value);
    }
    else if (std::holds_alternative<std::string>(value))
    {
      std::cout << std::get<std::string>(value);
    }
    else if (std::holds_alternative<std::monostate>(value))
    {
      std::cout << "NULL";
    }
  }

  void printResult(const QueryResult &result)
  {
    if (!result.success)
    {
      std::cout << result.message << '\n';
      return;
    }

    if (result.columnNames.empty())
    {
      std::cout << result.message << '\n';
      return;
    }

    for (size_t i = 0; i < result.columnNames.size(); ++i)
    {
      std::cout << result.columnNames[i];

      if (i + 1 < result.columnNames.size())
      {
        std::cout << " | ";
      }
    }

    std::cout << '\n';

    for (const auto &row : result.rows)
    {
      for (size_t i = 0; i < row.size(); ++i)
      {
        printValue(row[i]);

        if (i + 1 < row.size())
        {
          std::cout << " | ";
        }
      }

      std::cout << '\n';
    }
  }
}

Shell::Shell(DBEngine &engine) : engine_(engine) {}

void Shell::run()
{
  while (true)
  {
    std::cout << "db> ";

    std::string input;

    if (!std::getline(std::cin, input))
    {
      break;
    }

    if (input.empty())
    {
      continue;
    }

    try
    {
      // purpose of the class Tokenizer is to be used by Class Parser
      // only the method tonkenize() seems to be of use, since its the only public member function of class Tokenizer
      // do we really then need a class like Tokenizer ?

      Tokenizer tokenizer(input);

      // Maybe a parser should have a Tokenizer, composition style
      Parser parser(tokenizer.tokenize());

      Statement stmt = parser.parse();
      QueryResult result = engine_.execute(stmt);

      printResult(result);
    }
    catch (const std::exception &err)
    {
      std::cout << "Error: " << err.what() << '\n';
    }
  }

  std::cout << "Bye!\n";
}