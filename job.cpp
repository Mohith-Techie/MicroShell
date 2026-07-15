#include "job.h"
#include <iostream>
#include <unistd.h>
#include <signal.h>
#include <algorithm>
#include <sys/wait.h>

using namespace std;

vector<Job> job_list;
static int job_counter = 1;

void add_job(pid_t pgid, const string& command) {
    job_list.push_back({ job_counter++, pgid, command, true });
}

void remove_job(pid_t pgid) {
    job_list.erase(
        remove_if(job_list.begin(), job_list.end(),
                  [pgid](const Job& job) { return job.pgid == pgid; }),
        job_list.end());
}

void set_job_state(pid_t pgid, bool running) {
    for (auto& job : job_list)
        if (job.pgid == pgid)
            job.isRunning = running;
}

pid_t most_recent_job_pgid() {
    if (job_list.empty()) return -1;
    return job_list.back().pgid;
}

pid_t pgid_from_job_id(int id) {
    for (const auto& job : job_list)
        if (job.id == id)
            return job.pgid;
    return -1;
}

static Job* find_job(pid_t pgid) {
    for (auto& job : job_list)
        if (job.pgid == pgid)
            return &job;
    return nullptr;
}

// 1. `jobs` -- list every tracked job with its PGID, command, and state.
void list_jobs() {
    for (const auto& job : job_list) {
        cout << "[" << job.id << "] "
             << "PGID " << job.pgid << "  "
             << (job.isRunning ? "Running" : "Stopped") << "  "
             << job.command << endl;
    }
}

// 3. `fg [pgid]` -- resume a job in the FOREGROUND.
void bring_to_foreground(pid_t pgid) {
    Job* job = find_job(pgid);
    if (!job) { cerr << "fg: job not found (pgid " << pgid << ")\n"; return; }

    cout << job->command << endl;               // echo what we're resuming

    kill(-pgid, SIGCONT);                        // wake the group up
    job->isRunning = true;

    tcsetpgrp(STDIN_FILENO, pgid);               // hand it the terminal

    int status;
    waitpid(-pgid, &status, WUNTRACED);          // wait for the whole group

    tcsetpgrp(STDIN_FILENO, getpgrp());          // reclaim terminal (SIGTTOU is ignored)

    if (WIFSTOPPED(status))
        set_job_state(pgid, false);              // it stopped again (e.g. Ctrl+Z)
    else
        remove_job(pgid);                        // it finished -- drop it
}

// 2. `bg [pgid]` -- resume a job in the BACKGROUND.
void bring_to_background(pid_t pgid) {
    Job* job = find_job(pgid);
    if (!job) { cerr << "bg: job not found (pgid " << pgid << ")\n"; return; }

    kill(-pgid, SIGCONT);                        // resume the group
    job->isRunning = true;                       // mark it Running; terminal stays with the shell
    cout << "[" << job->id << "] " << job->command << " &" << endl;
}
