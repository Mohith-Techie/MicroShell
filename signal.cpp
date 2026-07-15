#include <csignal>
#include <unistd.h>
#include "microshell.h"

// Fix 2: The self-suspension bug.
//
// The interactive shell IGNORES the job-control signals. This does two things:
//   1. Ctrl+C / Ctrl+Z are delivered by the kernel directly to whichever
//      process group currently owns the terminal (the foreground child),
//      not to the shell -- so we don't need to forward anything by hand.
//   2. When the shell calls tcsetpgrp() to reclaim the terminal after a
//      foreground job finishes, it is (transiently) a background process
//      w.r.t. the terminal. tcsetpgrp() from a background process raises
//      SIGTTOU, whose default action is to STOP the process. Ignoring
//      SIGTTOU (and SIGTTIN) lets tcsetpgrp() succeed instead of freezing
//      the shell into "[1]+ Stopped ./MicroShell".
void setup_signal_handlers() {
    signal(SIGINT,  SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);   // <-- the actual fix for the self-suspend bug
    signal(SIGTTIN, SIG_IGN);
}

// Called in the CHILD after fork() and before execvp(), so the child reacts
// to Ctrl+C / Ctrl+Z normally (default dispositions) once it owns the terminal.
void reset_signals_for_child() {
    signal(SIGINT,  SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    signal(SIGTTOU, SIG_DFL);
    signal(SIGTTIN, SIG_DFL);
}