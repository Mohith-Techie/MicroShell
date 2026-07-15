#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>   // exit(), EXIT_SUCCESS
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "microshell.h"

using namespace std;

// Globals
bool is_background;
static vector<string> local_history;   // renamed to avoid clashing with <readline/history.h>

// Route a parsed line. Builtins only run for a single, non-piped command
// (they mutate the shell itself, e.g. cd); everything else goes to the
// pipeline executor.
static void run(vector<vector<string>>& commands) {
    if (commands.empty()) return;

    if (commands.size() == 1) {
        if (commands[0].empty()) return;
        if (handle_builtin(commands[0])) return;   // don't fork/exec builtins
    }
    run_pipeline(commands, is_background);
}

static bool read_line(std::string& line, const std::string& prompt) {
    char* input = readline(prompt.c_str());
    if (!input)                 // Ctrl+D / EOF
        exit(EXIT_SUCCESS);

    if (*input)                 // only remember non-empty lines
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
    setup_signal_handlers();    // Fix 2: shell ignores job-control signals

    char mode;
    check(mode, argc, argv);

    // Fix 2: put the shell in its own process group and take the terminal once,
    // so foreground/background ownership starts from a clean state. Safe now
    // that SIGTTOU is ignored.
    if (mode == INTERACTIVE && isatty(STDIN_FILENO)) {
        pid_t shell_pgid = getpid();
        setpgid(shell_pgid, shell_pgid);
        tcsetpgrp(STDIN_FILENO, shell_pgid);
    }

    if (mode == INTERACTIVE) {
        string line;
        while (true) {
            reap_background_jobs();     // Fix 4: clean up finished bg jobs each prompt

            char cwd[1024];
            if (getcwd(cwd, sizeof(cwd)) != nullptr) {
                string prompt = string("microshell:") + cwd + "$ ";
                if (!read_line(line, prompt))
                    break;
                parse_and_run(line);
            }
        }
    } else {
        string cmd(argv[2]);
        parse_and_run(cmd);
    }

    return 0;
}