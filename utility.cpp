#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdio>
#include "microshell.h"
#include "job.h"

using namespace std;

void exit_error(const char* source) {
    perror(source);
    _exit(EXIT_FAILURE);
}

// Fix 4: Zombie reaping for background jobs.
//
// Called once before each prompt. WNOHANG makes it non-blocking, so it just
// sweeps up any children that have changed state and returns immediately.
// WUNTRACED / WCONTINUED also catch stop/continue transitions.
//
// NOTE: remove_job() matches on pgid. For a single-process background job the
// reaped pid equals the pgid, so removal works. For a multi-stage background
// PIPELINE the member pids differ from the pgid, so the job entry is only
// removed once the group leader (pid == pgid) is reaped -- good enough here,
// but worth revisiting if you track per-member exit state.
void reap_background_jobs() {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        if (WIFEXITED(status) || WIFSIGNALED(status))
            remove_job(pid);
        // WIFSTOPPED / WIFCONTINUED: left in the job list; extend Job state
        // here if you want `jobs` to show live Running/Stopped transitions.
    }
}