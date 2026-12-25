#pragma once
#include <string>
#include <vector>
#include <unordered_map>

namespace santa {
using CsvRow = std::unordered_map<std::string, std::string>;
struct CsvTable {
    std::vector<std::string> headers;
    std::vector<CsvRow> rows;
};
CsvTable read_csv(const std::string& path);
void write_csv(const std::string& path,
               const std::vector<std::string>& headers,
               const std::vector<std::vector<std::string>>& rows);
std::string csv_escape(const std::string& value);
}
