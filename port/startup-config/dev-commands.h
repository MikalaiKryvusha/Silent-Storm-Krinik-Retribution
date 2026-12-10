#pragma once
#include <string>
#include <vector>

namespace kr { namespace startup {
using DeveloperHandler = std::string (*)(const std::vector<std::string>&);
const char* dispatchDeveloperCommand(const char* line, DeveloperHandler handler);
}}
