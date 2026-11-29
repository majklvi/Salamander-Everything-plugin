#pragma once
#include <string>
#include <vector>

struct EverythingFilter {
    std::wstring name;
    std::wstring expression;
    std::wstring builtinName;  // Original Everything name used to match Filters.csv overrides.
};

void RefreshFilterCatalog();
const std::vector<EverythingFilter>& FilterCatalog();
