#include <vector>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdio>
#include "microshell.h"
#include "job.h"

using namespace std;

// Fix 3: Robust multi-stage pipeline execution.
//
// One loop, one "previous read end" carried between stages, and rigorous
// closing of every pipe fd in both parent and child. This is what prevents
// the classic "the pipeline hangs" bug: if any process keeps a write end
// open, the reader never sees EOF. The golden rule enforced here is that after
// dup2() every process closes every pipe fd it still holds.
//
// It also replaces the previous rotating-buffer scheme, whose
// `alternate((int**)pipes)` cast an int[2][2] to int** -- undefined behavior.
//
// Fix 2 hooks in here too: the whole pipeline shares one process group (pgid),
// we hand that group the terminal with tcsetpgrp(), and each child restores
// default signal dispositions before exec.
void run_pipeline(const vector<vector<string>>& commands, bool background) {
    const size_t n = commands.size();
    if (n == 0) return;

    int prev_read = -1;         // read end of the previous pipe (this stage's stdin)
    pid_t pgid = 0;             // leader pid == group id for the whole pipeline
    vector<pid_t> pids;
    pids.reserve(n);

    for (size_t i = 0; i < n; ++i) {
        const bool last = (i + 1 == n);
        int fds[2] = { -1, -1 };
        if (!last && pipe(fds) == ERROR)
            exit_error("pipe");

        pid_t pid = fork();
        if (pid == ERROR) {
            exit_error("fork");
        } else if (pid == CHILD) {
            // ---------- CHILD ----------
            // Join the shared process group (leader creates it).
            if (pgid == 0) pgid = getpid();
            setpgid(0, pgid);
            reset_signals_for_child();          // Fix 2: default signal behavior

            if (prev_read != -1) { dup2(prev_read, STDIN_FILENO);  close(prev_read); }
            if (!last)           { dup2(fds[1],    STDOUT_FILENO); }

            // Close every leftover pipe fd BEFORE exec so readers get EOF.
            if (fds[0] != -1) close(fds[0]);
            if (fds[1] != -1) close(fds[1]);

            vector<string> args = commands[i];
            if (!apply_redirections(args))       // Fix 1: per-stage < > >>
                _exit(1);
            if (args.empty())                    // e.g. `> file` with no command
                _exit(0);

            vector<char*> argv;
            argv.reserve(args.size() + 1);
            for (auto& a : args)
                argv.push_back(const_cast<char*>(a.c_str()));
            argv.push_back(nullptr);

            execvp(argv[0], argv.data());        // execvp does PATH resolution
            perror(argv[0]);
            _exit(127);
        } else {
            // ---------- PARENT ----------
            if (pgid == 0) pgid = pid;
            setpgid(pid, pgid);                  // race-proof: set in both processes
            pids.push_back(pid);

            if (prev_read != -1) close(prev_read);   // drop the old read end
            if (!last) {
                close(fds[1]);                       // parent never writes
                prev_read = fds[0];                  // hand read end to next stage
            }
        }
    }
    if (prev_read != -1) close(prev_read);

    if (background) {
        add_job(pgid, commands[0].empty() ? "?" : commands[0][0]);
        printf("[bg] pgid %d\n", (int)pgid);
        return;
    }

    // ---- Foreground: give the pipeline the terminal, wait for every member ----
    tcsetpgrp(STDIN_FILENO, pgid);

    int status = 0;
    bool stopped = false;
    for (pid_t p : pids) {
        waitpid(p, &status, WUNTRACED);          // WUNTRACED so Ctrl+Z is observed
        if (WIFSTOPPED(status)) stopped = true;
    }

    tcsetpgrp(STDIN_FILENO, getpgrp());          // reclaim terminal (needs SIGTTOU ignored)

    if (stopped) {
        add_job(pgid, commands[0].empty() ? "?" : commands[0][0]);
        set_job_state(pgid, false);   // record it as Stopped, not Running
    }
}