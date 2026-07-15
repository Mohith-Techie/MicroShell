#include <vector>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include "microshell.h"

// Fix 1: The redirection parsing & execution bug.
//
// The old code called erase_from(args, 2), which always erased the FIRST two
// tokens of the vector instead of the operator + filename at their real
// position -- so `echo "test" > test.txt` left argv = [">", "test.txt"] and
// execvp failed with "No such file or directory".
//
// This version scans the args, sets up each redirection with dup2(), and
// erases the operator + filename AT their actual index i, leaving a clean argv
// that contains only the command and its real arguments. Supports  <  >  >>.
// Returns false on any I/O or syntax error (caller should abort the child).
bool apply_redirections(std::vector<std::string>& args) {
    for (size_t i = 0; i < args.size(); /* i advanced conditionally */) {
        int fd = -1;
        int target = -1;

        if (args[i] == "<") {
            if (i + 1 >= args.size()) { std::fprintf(stderr, "syntax error near '<'\n"); return false; }
            fd = open(args[i + 1].c_str(), O_RDONLY);
            target = STDIN_FILENO;
        } else if (args[i] == ">") {
            if (i + 1 >= args.size()) { std::fprintf(stderr, "syntax error near '>'\n"); return false; }
            fd = open(args[i + 1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            target = STDOUT_FILENO;
        } else if (args[i] == ">>") {
            if (i + 1 >= args.size()) { std::fprintf(stderr, "syntax error near '>>'\n"); return false; }
            fd = open(args[i + 1].c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
            target = STDOUT_FILENO;
        } else if (args[i] == "2>") {
            if (i + 1 >= args.size()) { std::fprintf(stderr, "syntax error near '2>'\n"); return false; }
            fd = open(args[i + 1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            target = STDERR_FILENO;
        } else {
            ++i;                 // ordinary argument -- keep it, move on
            continue;
        }

        if (fd < 0) { perror("open"); return false; }
        if (dup2(fd, target) < 0) { perror("dup2"); close(fd); return false; }
        close(fd);

        // Remove operator + filename at their real position; do NOT advance i,
        // the vector shrank so the next token now sits at index i.
        args.erase(args.begin() + i, args.begin() + i + 2);
    }
    return true;
}