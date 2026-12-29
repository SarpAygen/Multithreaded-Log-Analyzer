#include "analyzer.h"
#include <cassert>
#include <iostream>
#include <sstream>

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

    AnalysisResult repeatedResult;
    LogEntry repeatedEntry;

    bool firstValid = processLine(
        "2026-11-05 14:32:12 ERROR Connection failed",
        repeatedEntry, repeatedResult);

    bool secondValid = processLine(
        "2026-11-05 14:33:00 ERROR Connection failed",
        repeatedEntry, repeatedResult);

    assert(firstValid);
    assert(secondValid);
    assert(repeatedResult.lineCount == 2);
    assert(repeatedResult.errorCount == 2);
    assert(repeatedResult.malformedCount == 0);
    assert(repeatedResult.errorCounts.size() == 1);
    assert(repeatedResult.errorCounts.at("Connection failed") == 2);

    std::cout << "Repeated error test passed.\n";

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

    assert(isValidTimestamp("2026-11-05 14:32:10"));
    assert(!isValidTimestamp("2026-1X-05 14:32:10"));
    assert(!isValidTimestamp("2026/11/05 14:32:10"));
    assert(!isValidTimestamp("2026-11-05"));

    std::cout << "Timestamp format tests passed.\n";

    AnalysisResult blankResult;
    LogEntry blankEntry;

    bool blankValid = processLine("", blankEntry, blankResult);

    assert(!blankValid);
    assert(blankResult.lineCount == 1);
    assert(blankResult.malformedCount == 1);
    assert(blankResult.infoCount == 0);
    assert(blankResult.warnCount == 0);
    assert(blankResult.errorCount == 0);
    assert(blankResult.errorCounts.empty());

    std::cout << "Blank line test passed.\n";

    std::istringstream emptyInput("");
    AnalysisResult emptyResult;

    bool readSucceeded = analyzeStream(emptyInput, emptyResult);

    assert(readSucceeded);
    assert(emptyResult.lineCount == 0);
    assert(emptyResult.malformedCount == 0);
    assert(emptyResult.infoCount == 0);
    assert(emptyResult.warnCount == 0);
    assert(emptyResult.errorCount == 0);
    assert(emptyResult.errorCounts.empty());

    std::cout << "Empty stream test passed.\n";

    std::istringstream mixedInput(
    "2026-11-05 14:32:10 INFO Application started\n"
    "invalid entry\n"
    "2026-11-05 14:32:12 ERROR Connection failed\n");

    AnalysisResult mixedResult;
    bool mixedSucceeded = analyzeStream(mixedInput, mixedResult);

    assert(mixedSucceeded);
    assert(mixedResult.lineCount == 3);
    assert(mixedResult.malformedCount == 1);
    assert(mixedResult.infoCount == 1);
    assert(mixedResult.warnCount == 0);
    assert(mixedResult.errorCount == 1);
    assert(mixedResult.errorCounts.at("Connection failed") == 1);

    std::cout << "Mixed stream test passed.\n";

    AnalysisResult fileResult;
    bool fileSucceeded = analyzeFile("sample.log", fileResult);

    assert(fileSucceeded);
    assert(fileResult.lineCount == 12);
    assert(fileResult.malformedCount == 4);
    assert(fileResult.infoCount == 1);
    assert(fileResult.warnCount == 1);
    assert(fileResult.errorCount == 6);
    assert(fileResult.errorCounts.size() == 3);
    assert(fileResult.errorCounts.at("Failed to open configuration file") == 3);
    assert(fileResult.errorCounts.at("Database connection failed") == 2);
    assert(fileResult.errorCounts.at("Failed to open \"config\", retrying") == 1);

    std::cout << "Sample file test passed.\n";

    AnalysisResult missingResult;
    bool missingSucceeded = analyzeFile(
        "does-not-exist.log", missingResult);

    assert(!missingSucceeded);
    assert(missingResult.lineCount == 0);
    assert(missingResult.malformedCount == 0);
    assert(missingResult.infoCount == 0);
    assert(missingResult.warnCount == 0);
    assert(missingResult.errorCount == 0);
    assert(missingResult.errorCounts.empty());

    std::cout << "Missing file test passed.\n";
}
