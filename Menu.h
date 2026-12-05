#pragma once

#include <string>

// Loads the workload file at path, then shows the main menu until the user exits.
// Returns 0 on a normal exit, or 1 if the first file could not be loaded.
int runMenu(const std::string& path);
