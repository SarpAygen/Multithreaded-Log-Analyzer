#include "analyzer.h"
#include <sstream>
#include <fstream>

void recordEntry(const LogEntry& entry, AnalysisResult& result) {
    if (entry.severity == "INFO") {
        ++result.infoCount;
    } else if (entry.severity == "WARN") {
        ++result.warnCount;
    } else if (entry.severity == "ERROR") {
        ++result.errorCount;
        ++result.errorCounts[entry.message];
    }
}

bool isValidTimestamp(const std::string& timestamp) {

    if (timestamp.size() != 19) {
        return false;
    }

    if (timestamp[4] != '-' || timestamp[7] != '-' ||
        timestamp[10] != ' ' ||
        timestamp[13] != ':' || timestamp[16] != ':') {
        return false;
    }

    for (std::size_t i = 0; i < timestamp.size(); ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16) {
            continue;
        }

        if (timestamp[i] < '0' || timestamp[i] > '9') {
            return false;
        }
    }
    return true;
}

bool parseLogEntry(const std::string& line, LogEntry& entry) {

    std::istringstream stream(line);
    std::string date;
    std::string time;

    if (!(stream >> date >> time >> entry.severity)) {
        return false;
    }

    entry.timestamp = date + " " + time;

    if (!isValidTimestamp(entry.timestamp)) {
        return false;
    }

    std::getline(stream, entry.message);
    if (entry.message.empty() || entry.message.front() != ' ') {
        return false;
    }

    entry.message.erase(0, 1);

    if (entry.message.find_first_not_of(" \t\r\n") == std::string::npos) {
        return false;
    }

    if (entry.severity != "INFO" && entry.severity != "WARN" && entry.severity != "ERROR") {
        return false;
    }

    if (line != entry.timestamp + " " + entry.severity + " " + entry.message) {
        return false;
    }

    return true;
}

bool processLine(const std::string& line, LogEntry& entry, AnalysisResult& result) { 
    ++result.lineCount;

    if (!parseLogEntry(line, entry)) {
        ++result.malformedCount;
        return false;
    }

    recordEntry(entry, result);
    return true;
}

bool analyzeStream(std::istream& input, AnalysisResult& result) {
    std::string line;

    while (std::getline(input, line)) {
        LogEntry entry;
        processLine(line, entry, result);
    }

    return !input.bad();
}

bool analyzeFile(const std::string& filePath, AnalysisResult& result) {
    std::ifstream input(filePath);

    if (!input.is_open()) {
        return false;
    }

    return analyzeStream(input, result);
}