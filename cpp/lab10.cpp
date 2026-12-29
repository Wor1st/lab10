#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

const std::string kData = "data/";

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool writeText(const std::string& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "Cannot write file: " << path << "\n";
        return false;
    }
    file << text;
    return static_cast<bool>(file);
}

bool filterErrors(const std::string& source, const std::string& destination) {
    std::ifstream file(source);
    if (!file.is_open()) {
        std::cerr << "Cannot open file: " << source << "\n";
        return false;
    }
    std::vector<std::string> matches;
    std::string line;
    while (std::getline(file, line)) {
        if (line.find("ERROR") != std::string::npos) matches.push_back(line);
    }
    for (const auto& match : matches) std::cout << match << "\n";
    if (!destination.empty()) {
        std::ostringstream content;
        for (const auto& match : matches) content << match << "\n";
        if (!writeText(destination, content.str())) return false;
    }
    std::cout << "ERROR lines: " << matches.size() << "\n";
    return true;
}

bool numberStatistics(const std::string& source, const std::string& destination) {
    std::ifstream file(source);
    if (!file.is_open()) {
        std::cerr << "Cannot open file: " << source << "\n";
        return false;
    }
    std::vector<double> numbers;
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        const std::string value = trim(line);
        if (value.empty()) continue;
        try {
            size_t parsed = 0;
            const double number = std::stod(value, &parsed);
            if (parsed != value.size()) throw std::invalid_argument("trailing text");
            numbers.push_back(number);
        } catch (const std::exception&) {
            std::cout << "Skipped invalid line " << lineNumber << ": " << value << "\n";
        }
    }
    if (numbers.empty()) {
        std::cerr << "No valid numbers found.\n";
        return false;
    }
    double total = 0.0;
    for (double number : numbers) total += number;
    std::ostringstream result;
    result << "Number count: " << numbers.size() << "\n"
           << "Sum: " << total << "\n"
           << "Average: " << total / numbers.size() << "\n"
           << "Maximum: " << *std::max_element(numbers.begin(), numbers.end()) << "\n";
    std::cout << result.str();
    if (!destination.empty() && !writeText(destination, result.str())) return false;
    return true;
}

std::vector<std::string> parseCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    for (size_t index = 0; index < line.size(); ++index) {
        const char ch = line[index];
        if (ch == '"') {
            if (quoted && index + 1 < line.size() && line[index + 1] == '"') {
                field += '"';
                ++index;
            } else {
                quoted = !quoted;
            }
        } else if (ch == ',' && !quoted) {
            fields.push_back(field);
            field.clear();
        } else {
            field += ch;
        }
    }
    fields.push_back(field);
    return fields;
}

struct GradeSummary {
    double groupAverage = 0.0;
    std::map<std::string, std::pair<int, int>> students;
    std::vector<std::string> excellent;
};

bool analyzeGrades(const std::string& source) {
    std::ifstream file(source);
    if (!file.is_open()) {
        std::cerr << "Cannot open CSV file: " << source << "\n";
        return false;
    }
    std::string line;
    if (!std::getline(file, line)) {
        std::cerr << "CSV file is empty.\n";
        return false;
    }
    const auto header = parseCsvRow(line);
    const std::string nameHeader = "ФИО";
    const std::string gradeHeader = "Оценка";
    const auto nameIt = std::find(header.begin(), header.end(), nameHeader);
    const auto gradeIt = std::find(header.begin(), header.end(), gradeHeader);
    if (nameIt == header.end() || gradeIt == header.end()) {
        std::cerr << "CSV must contain ФИО and Оценка columns.\n";
        return false;
    }
    const size_t nameIndex = static_cast<size_t>(std::distance(header.begin(), nameIt));
    const size_t gradeIndex = static_cast<size_t>(std::distance(header.begin(), gradeIt));
    std::map<std::string, std::vector<int>> grades;
    int total = 0;
    int lineNumber = 1;
    while (std::getline(file, line)) {
        ++lineNumber;
        const auto row = parseCsvRow(line);
        if (row.size() <= std::max(nameIndex, gradeIndex)) {
            std::cerr << "Invalid CSV row " << lineNumber << ".\n";
            return false;
        }
        const std::string name = trim(row[nameIndex]);
        try {
            std::stringstream gradeStream(trim(row[gradeIndex]));
            int grade = 0;
            if (!(gradeStream >> grade)) throw std::invalid_argument("not an integer");
            gradeStream >> std::ws;
            if (!gradeStream.eof()) throw std::invalid_argument("trailing text");
            if (name.empty() || grade < 2 || grade > 5) throw std::invalid_argument("range");
            grades[name].push_back(grade);
            ++total;
        } catch (const std::exception&) {
            std::cerr << "Invalid student or grade on CSV row " << lineNumber << ".\n";
            return false;
        }
    }
    if (total == 0) {
        std::cerr << "CSV contains no grades.\n";
        return false;
    }
    int sum = 0;
    for (const auto& [name, values] : grades) {
        int studentSum = 0;
        bool allFives = true;
        for (int grade : values) {
            sum += grade;
            studentSum += grade;
            allFives = allFives && grade == 5;
        }
        std::cout << name << ": " << std::fixed << std::setprecision(2)
                  << static_cast<double>(studentSum) / values.size() << "\n";
        if (allFives) std::cout << "EXCELLENT: " << name << "\n";
    }
    std::cout << "Group average: " << std::fixed << std::setprecision(2)
              << static_cast<double>(sum) / total << "\n";
    std::cout << "Excellent students are those with only grade 5.\n";
    return true;
}

bool analyzeLogs(const std::string& source, const std::string& destination) {
    std::ifstream file(source);
    if (!file.is_open()) {
        std::cerr << "Cannot open log file: " << source << "\n";
        return false;
    }
    const std::regex pattern(
        R"(^\d{4}-\d{2}-\d{2}\s+\d{2}:\d{2}:\d{2}\s+\[([A-Za-z]+)\]\s+)"
        R"(((?:25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)(?:\.(?:25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)){3})\s+-\s+(.*)$)");
    std::map<std::string, int> levels;
    std::map<std::string, int> errorIps;
    std::set<std::string> uniqueIps;
    std::string line;
    int total = 0;
    int malformed = 0;
    while (std::getline(file, line)) {
        std::smatch match;
        if (!std::regex_match(line, match, pattern)) {
            ++malformed;
            continue;
        }
        std::string level = match[1].str();
        std::transform(level.begin(), level.end(), level.begin(),
                       [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        const std::string ip = match[2].str();
        ++total;
        ++levels[level];
        uniqueIps.insert(ip);
        if (level == "ERROR") ++errorIps[ip];
    }
    std::ostringstream report;
    report << "Parsed log entries: " << total << "\nLevels:\n";
    for (const auto& [level, count] : levels) report << "  " << level << ": " << count << "\n";
    report << "Unique IP addresses: " << uniqueIps.size() << "\n"
           << "Malformed lines skipped: " << malformed << "\n";
    if (!errorIps.empty()) {
        const auto worst = std::max_element(
            errorIps.begin(), errorIps.end(), [](const auto& left, const auto& right) {
                if (left.second != right.second) return left.second < right.second;
                return left.first > right.first;
            });
        report << "Most ERROR records: " << worst->first << " (" << worst->second << ")\n";
    } else {
        report << "No ERROR records.\n";
    }
    std::cout << report.str();
    return writeText(destination, report.str());
}

void printUsage() {
    std::cout << "Usage: lab10 <filter-errors|numbers|grades|analyze-logs> [file] [output]\n";
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc < 2) {
        printUsage();
        return 2;
    }
    const std::string command = argv[1];
    const std::string file = argc > 2 ? argv[2] : "";
    const std::string output = argc > 3 ? argv[3] : "";
    if (command == "filter-errors")
        return filterErrors(file.empty() ? kData + "app.log" : file, output) ? 0 : 1;
    if (command == "numbers")
        return numberStatistics(file.empty() ? kData + "numbers.txt" : file, output) ? 0 : 1;
    if (command == "grades") return analyzeGrades(file.empty() ? kData + "grades.csv" : file) ? 0 : 1;
    if (command == "analyze-logs")
        return analyzeLogs(file.empty() ? kData + "app.log" : file,
                           output.empty() ? "output/report.txt" : output)
                   ? 0
                   : 1;
    printUsage();
    return 2;
}
