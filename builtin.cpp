#include <iostream>
#include <unistd.h>
#include <vector>
#include <string>
#include <cstdlib>
#include <cstring>
#include "microshell.h"
#include "job.h"

using namespace std;

bool handle_builtin(const vector<string>& args) {
    if (args.empty()) return false;

    if (args[0] == "jobs") {
        list_jobs();
        return true;
    }

    // fg / bg take an OPTIONAL job id (the small [id] shown by `jobs`, e.g.
    // `fg 1`); with no argument they act on the most recent job. Either way we
    // intercept the command and return true so it never falls through to
    // run_pipeline().
    if (args[0] == "fg" || args[0] == "bg") {
        pid_t pgid = -1;
        if (args.size() >= 2) {
            int id;
            try {
                id = std::stoi(args[1]);
            } catch (...) {
                cerr << args[0] << ": invalid job id '" << args[1] << "'\n";
                return true;
            }
            pgid = pgid_from_job_id(id);
            if (pgid <= 0) {
                cerr << args[0] << ": no such job [" << id << "]\n";
                return true;
            }
        } else {
            pgid = most_recent_job_pgid();
            if (pgid <= 0) {
                cerr << args[0] << ": no current job\n";
                return true;
            }
        }

        if (args[0] == "fg")
            bring_to_foreground(pgid);
        else
            bring_to_background(pgid);
        return true;
    }

    if (args[0] == "exit") {
        exit(0);
    }

    if (args[0] == "pwd") {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) != nullptr)
            cout << cwd << endl;
        else
            perror("pwd failed");
        return true;
    }

    if (args[0] == "cd") {
        const char* path = args.size() > 1 ? args[1].c_str() : getenv("HOME");
        if (chdir(path) != 0)
            perror("cd failed");
        return true;
    }

    return false;  // Not a built-in
}
