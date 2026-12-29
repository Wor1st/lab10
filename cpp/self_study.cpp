#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

const std::string kTasksFile = "data/tasks.txt";

int appendNotes(const std::string& path) {
    std::cout << "Enter note lines; an empty line finishes input.\n";
    std::ofstream output(path, std::ios::app);
    if (!output.is_open()) {
        std::cerr << "Cannot open file for appending: " << path << "\n";
        return 1;
    }
    std::string line;
    while (std::getline(std::cin, line) && !line.empty()) output << line << "\n";
    output.close();
    std::ifstream input(path);
    if (!input.is_open()) {
        std::cerr << "Cannot reopen file: " << path << "\n";
        return 1;
    }
    std::cout << "Saved notes:\n";
    while (std::getline(input, line)) std::cout << line << "\n";
    return 0;
}

std::vector<std::string> loadTasks() {
    std::ifstream file(kTasksFile);
    std::vector<std::string> tasks;
    std::string line;
    while (std::getline(file, line)) tasks.push_back(line);
    return tasks;
}

bool saveTasks(const std::vector<std::string>& tasks) {
    std::ofstream file(kTasksFile);
    if (!file.is_open()) {
        std::cerr << "Cannot write task file: " << kTasksFile << "\n";
        return false;
    }
    for (const auto& task : tasks) file << task << "\n";
    return true;
}

void printTasks(const std::vector<std::string>& tasks) {
    if (tasks.empty()) {
        std::cout << "Task list is empty.\n";
        return;
    }
    for (size_t index = 0; index < tasks.size(); ++index)
        std::cout << index + 1 << ". " << tasks[index] << "\n";
}

int manageTasks(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: self_study todo <list|add|done> [text or number]\n";
        return 2;
    }
    const std::string action = argv[2];
    auto tasks = loadTasks();
    if (action == "add") {
        if (argc < 4) {
            std::cerr << "Provide task text.\n";
            return 2;
        }
        std::ostringstream text;
        for (int index = 3; index < argc; ++index) {
            if (index > 3) text << " ";
            text << argv[index];
        }
        tasks.push_back("[ ] " + text.str());
    } else if (action == "done") {
        if (argc < 4) {
            std::cerr << "Provide task number.\n";
            return 2;
        }
        try {
            const int index = std::stoi(argv[3]) - 1;
            if (index < 0 || static_cast<size_t>(index) >= tasks.size()) {
                std::cerr << "Task number not found.\n";
                return 2;
            }
            if (tasks[index].rfind("[ ] ", 0) == 0) tasks[index].replace(1, 1, "X");
        } catch (const std::exception&) {
            std::cerr << "Task number must be an integer.\n";
            return 2;
        }
    } else if (action != "list") {
        std::cerr << "Unknown todo action.\n";
        return 2;
    }
    if (action != "list" && !saveTasks(tasks)) return 1;
    printTasks(tasks);
    return 0;
}

int safeRead(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "File is unavailable for reading: " << path << "\n";
        return 0;
    }
    std::string line;
    while (std::getline(file, line)) std::cout << line << "\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc < 2) {
        std::cout << "Usage: self_study <notes|todo|safe-read> [arguments]\n";
        return 2;
    }
    const std::string command = argv[1];
    if (command == "notes") return appendNotes(argc > 2 ? argv[2] : "data/notes.txt");
    if (command == "todo") return manageTasks(argc, argv);
    if (command == "safe-read") {
        if (argc < 3) {
            std::cerr << "Provide a file path.\n";
            return 2;
        }
        return safeRead(argv[2]);
    }
    std::cout << "Tasks 2-5 are available through the lab10 executable.\n";
    std::cout << "Commands: numbers, grades, filter-errors, analyze-logs.\n";
    return 2;
}
