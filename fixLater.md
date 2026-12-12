raw strings everywhere, might need to get string_view

std::visit eventually, also templated maybe for operators like =,>,<

currently Schema = vector<ColumnSchema>, so have to write free functions like find
ColumnIndex, count PK, might want to make Schema a class and add these as methods

writeCatalog creates tableNames every time, too expensive, refactor that somwhow

ValueType is now a little conceptually awkward because Value itself already encodes the active alternative. It may still be useful for serialization metadata in the current persistence format, but later, when row encoding becomes schema-driven, we may find that ValueType has much less reason to exist.

AST inside IntLiteral stores int, what if user inserts 9999999999, also it doesnt fit with DbInt, we should consider int validation and use fixed width integer.
