#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <map>
#include <vector>
#include <utility>
#include <algorithm>
#include "analyzer.h"

struct FilterOptions {
    std::string severity;
    std::string keyword;
    std::string startTime;
    std::string endTime;
};

bool matchesFilters(const LogEntry& entry, const FilterOptions& filters) {
    return (filters.severity.empty() || entry.severity == filters.severity) &&
           (filters.keyword.empty() ||
            entry.message.find(filters.keyword) != std::string::npos) &&
           (filters.startTime.empty() || entry.timestamp >= filters.startTime) &&
           (filters.endTime.empty() || entry.timestamp <= filters.endTime);
}


std::string escapeCsv(const std::string& text) {
    std::string result = "\"";

    for (char character : text) {
        if (character == '"') {
            result += '"';
        }

        result += character;
    }

    result += '"';
    return result;
}

int main(int argc, char* argv[]) {

    if (argc == 2 && std::string(argv[1]) == "--help") {
        std::cout << "Usage: log_analyzer.exe <log-file> [--severity LEVEL] [--keyword TEXT] [--start TIME] [--end TIME] [--csv PATH]\n";
        std::cout << "Read a log file and summarize valid entries and errors.\n";
        std::cout << "  --severity LEVEL  Display only INFO, WARN, or ERROR entries.\n";
        std::cout << "Summary counts include all valid entries, regardless of filters.\n";
        std::cout << "  --keyword TEXT    Display messages containing TEXT (case-sensitive).\n";
        std::cout << "                    Quote TEXT if it contains spaces.\n";
        std::cout << "  --start TIME      Include entries at or after TIME.\n";
        std::cout << "  --end TIME        Include entries at or before TIME.\n";
        std::cout << "                    Format: \"YYYY-MM-DD HH:MM:SS\" (quote the value).\n";
        std::cout << "  --csv PATH        Write all summary counts and ranked errors to CSV.\n";
        std::cout << "                    Replaces the output file if it exists.\n";
        return 0;
    }

    if (argc < 2 || argc % 2 != 0) {
        std::cerr << "Usage: log_analyzer.exe <log-file> [--severity LEVEL] [--keyword TEXT] [--start TIME] [--end TIME] [--csv PATH]\n";
        return 1;
    }

    std::string filePath = argv[1];
    std::ifstream logFile(filePath);

    if (!logFile.is_open()) {
        std::cerr << "Could not open " << filePath << '\n';
        return 1;
    }

    std::string line;

    AnalysisResult result;
    FilterOptions filters;
    std::string csvPath = "";

    for (int i = 2; i < argc; i += 2) {

        if (std::string(argv[i]) == "--csv") {
            csvPath = argv[i + 1];

            if (csvPath.empty()) {
                std::cerr << "CSV output path must not be empty.\n";
                return 1;
            }

            continue;
        }

        if (std::string(argv[i]) == "--start") {
            filters.startTime = argv[i + 1];
            continue;
        }

        if (std::string(argv[i]) == "--end") {
            filters.endTime = argv[i + 1];
            continue;
        }

        if (std::string(argv[i]) == "--keyword") {
            filters.keyword = argv[i + 1];
            continue;
        }

        if (std::string(argv[i]) != "--severity") {
            std::cerr << "Unknown option: " << argv[i] << '\n';
            return 1;
        }

        filters.severity = argv[i + 1];

        if (filters.severity != "INFO" && filters.severity != "WARN" && filters.severity != "ERROR") {
            std::cerr << "Severity must be INFO, WARN, or ERROR.\n";
            return 1;
        }
    }

    if ((!filters.startTime.empty() && !isValidTimestamp(filters.startTime)) || (!filters.endTime.empty() && !isValidTimestamp(filters.endTime))) {
        std::cerr << "Time boundaries must use YYYY-MM-DD HH:MM:SS.\n";
        return 1;
    }
    if (!filters.startTime.empty() && !filters.endTime.empty() && filters.startTime > filters.endTime) {
        std::cerr << "Start time must not be after end time.\n";
        return 1;
    }

    while (std::getline(logFile, line)) {
        LogEntry entry;

        if (!processLine(line, entry, result)) {
            std::cerr << "Malformed entry on line " << result.lineCount << '\n';
            continue;
        }

        if (matchesFilters(entry, filters)) {
            std::cout << entry.severity << ": " << entry.message << '\n';
        }
    }

    if (logFile.bad()) {
        std::cerr << "An error occurred while reading sample.log\n";
        return 1;
    }

    std::cout << "INFO entries: " << result.infoCount << '\n';
    std::cout << "WARN entries: " << result.warnCount << '\n';
    std::cout << "ERROR entries: " << result.errorCount << '\n';
    std::cout << "Malformed entries: " << result.malformedCount << '\n';

    std::vector<std::pair<std::string, int>> sortedErrors(
        result.errorCounts.begin(), result.errorCounts.end());

    std::sort(sortedErrors.begin(), sortedErrors.end(),
        [](const auto& a, const auto& b) {
            if (a.second != b.second) {
                return a.second > b.second;
            }
            return a.first < b.first;
        });

    std::cout << "Error message counts:\n";

    for (const auto& item : sortedErrors) {
        std::cout << item.second << " occurrence(s): " << item.first << '\n';
    }

    if (result.lineCount == 0) {
        std::cout << "The log file is empty.\n";
    }

    if (!csvPath.empty()) {
        std::ofstream csvFile(csvPath);

        if (!csvFile.is_open()) {
            std::cerr << "Could not open CSV output: " << csvPath << '\n';
            return 1;
        }

        csvFile << "type,label,count\n";
        csvFile << "severity,INFO," << result.infoCount << '\n';
        csvFile << "severity,WARN," << result.warnCount << '\n';
        csvFile << "severity,ERROR," << result.errorCount << '\n';
        csvFile << "input,malformed," << result.malformedCount << '\n';

        for (const auto& item : sortedErrors) {
            csvFile << "error_message,"
                    << escapeCsv(item.first) << ','
                    << item.second << '\n';
        }

        csvFile.close();

        if (!csvFile) {
            std::cerr << "Failed to write CSV output: " << csvPath << '\n';
            return 1;
        }
    }
    return 0;
}