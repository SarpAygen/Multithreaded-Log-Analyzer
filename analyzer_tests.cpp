#include "analyzer.h"
#include <cassert>
#include <iostream>

int main() {
    AnalysisResult result;
    LogEntry entry;

    bool valid = processLine(
        "2026-11-05 14:32:12 ERROR Configuration failed",
        entry, result);

    assert(valid);
    assert(entry.timestamp == "2026-11-05 14:32:12");
    assert(entry.severity == "ERROR");
    assert(entry.message == "Configuration failed");
    assert(result.infoCount == 0);
    assert(result.warnCount == 0);
    assert(result.lineCount == 1);
    assert(result.errorCount == 1);
    assert(result.malformedCount == 0);
    assert(result.errorCounts.at("Configuration failed") == 1);

    std::cout << "Valid ERROR entry test passed.\n";

    AnalysisResult malformedResult;
    LogEntry malformedEntry;

    bool malformedValid = processLine(
        "not a valid log entry", malformedEntry, malformedResult);

    assert(!malformedValid);
    assert(malformedResult.lineCount == 1);
    assert(malformedResult.malformedCount == 1);
    assert(malformedResult.infoCount == 0);
    assert(malformedResult.warnCount == 0);
    assert(malformedResult.errorCount == 0);
    assert(malformedResult.errorCounts.empty());

    std::cout << "Malformed entry test passed.\n";
}