#pragma once
#include <vector>
#include <string>
#include <sys/types.h>
using namespace std;

struct Job {
    int id;             // human-friendly sequential id
    pid_t pgid;         // process group id (used by kill/waitpid/tcsetpgrp)
    string command;     // command name for display
    bool isRunning;     // true = Running, false = Stopped
};

extern vector<Job> job_list;

// Tracking
void add_job(pid_t pgid, const string& command);
void remove_job(pid_t pgid);
void set_job_state(pid_t pgid, bool running);   // flip Running/Stopped
pid_t most_recent_job_pgid();                    // -1 if there are no jobs
pid_t pgid_from_job_id(int id);                  // map the small [id] -> pgid, -1 if unknown

// Built-in command implementations
void list_jobs();                        // `jobs`
void bring_to_foreground(pid_t pgid);    // `fg [pgid]`
void bring_to_background(pid_t pgid);    // `bg [pgid]`
