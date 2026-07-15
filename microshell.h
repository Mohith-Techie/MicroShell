#pragma once

#include <vector>
#include <string>

#define CHILD 0
#define ERROR -1
#define INTERACTIVE 'i'
#define COMMANDLINE 'c'

// ---- Globals ----
extern bool is_background;

// ---- Parsing (parse.cpp) ----
std::vector<std::vector<std::string>> parse(const std::string& line);
std::string expand_env(const std::string& token);   // Fix 4: $VAR expansion

// ---- Execution (execute.cpp) ----
void run_pipeline(const std::vector<std::vector<std::string>>& commands, bool background);

// ---- Redirection (redirect.cpp) ----
bool apply_redirections(std::vector<std::string>& args);   // Fix 1

// ---- Builtins (builtin.cpp) ----
bool handle_builtin(const std::vector<std::string>& args);

// ---- Signals (signal.cpp) ----
void setup_signal_handlers();       // Fix 2: shell ignores job-control signals
void reset_signals_for_child();     // Fix 2: child restores default dispositions

// ---- Utility (utility.cpp) ----
void reap_background_jobs();         // Fix 4: WNOHANG zombie reaping
void exit_error(const char* source);