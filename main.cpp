#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>   // REQUIRED for exit() and EXIT_SUCCESS
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "microshell.h"

using namespace std;

// Globals
int pipe_count;
int I;
bool is_background;
static vector<string> local_history; // Renamed to avoid conflicts with <readline/history.h>

static void run(vector<vector<string>>& commands) {
    I = -1;
    // Cast commands.size() to int to fix the signed/unsigned comparison error
    while (++I < static_cast<int>(commands.size())) {
        if (!commands[I].empty()) {
            if (handle_builtin(commands[I]))
                continue;  // Don't execvp if built-in handled
            execute(commands[I]);
        }
    }
}

static bool read_line(std::string& line, const std::string& prompt) {
    char* input = readline(prompt.c_str());
    if (!input)  // Ctrl+D or EOF
        exit(EXIT_SUCCESS);
        
    if (*input)  // Only add non-empty inputs to history
        add_history(input);
        
    line = std::string(input);
    free(input);
    return true;
}

static void check(char& mode, int argc, char** argv) {
    if (argc == 1)
        mode = INTERACTIVE;
    else if (argc == 3 && string(argv[1]) == "-c")
        mode = COMMANDLINE;
    else
        exit_error("check");
}

static void parse_and_run(string& line) {
    local_history.push_back(line);
    
    is_background = !line.empty() && line.back() == '&';
    if (is_background)
        line.pop_back();

    auto commands = parse(line);
    run(commands);
}

int main(int argc, char** argv) {
    setup_signal_handlers();
    char mode;
    check(mode, argc, argv);

    if (mode == INTERACTIVE) {
        string line;
        while (true) {
            char cwd[1024];
            // Added a nullptr check for safety when getting the directory
            if (getcwd(cwd, sizeof(cwd)) != nullptr) { 
                string prompt = string("microshell:") + cwd + "$ ";
                if (!read_line(line, prompt))
                    break;
                parse_and_run(line);
            }
        }
    }
    else {
        string cmd(argv[2]);
        parse_and_run(cmd);
    }
    
    return 0;
}