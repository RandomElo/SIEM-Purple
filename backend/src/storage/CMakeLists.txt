# Module storage (domaine B. Coeur) : targets et tests de ce module.
find_package(SQLite3 REQUIRED)

add_library(siem_storage storage.c)
target_link_libraries(siem_storage PUBLIC SQLite::SQLite3)

siem_add_test(test_storage tests/test_storage.c LIBS siem_storage)
