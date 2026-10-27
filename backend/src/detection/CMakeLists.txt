# Module detection (domaine B. Coeur) : targets et tests de ce module.
add_library(siem_detection detection.c)

siem_add_test(test_detection tests/test_detection.c LIBS siem_detection)
