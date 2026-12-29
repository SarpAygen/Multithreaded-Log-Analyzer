#pragma once

#include <map>
#include <string>
#include <istream>


struct AnalysisResult {
    int lineCount = 0;
    int malformedCount = 0;
    int infoCount = 0;
    int warnCount = 0;
    int errorCount = 0;
    std::map<std::string, int> errorCounts;
};

struct LogEntry {
    std::string timestamp;
    std::string severity;
    std::string message;
};

void recordEntry(const LogEntry& entry, AnalysisResult& result);

bool isValidTimestamp(const std::string& timestamp);

bool parseLogEntry(const std::string& line, LogEntry& entry);

bool processLine(const std::string& line, LogEntry& entry, AnalysisResult& result);

bool analyzeStream(std::istream& input, AnalysisResult& result);

bool analyzeFile(const std::string& filePath, AnalysisResult& result);