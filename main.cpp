#include <iostream>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/errno.h>
#include <sys/user.h>
#include <signal.h>
#include <string>

int main(int argc, char* argv[]) {
    std::string policy = "fifo";
    bool verbose = false;
    int program_index = 1;

    while (program_index < argc) {
        std::string arg = argv[program_index];

        if (arg == "-p") {
            if (program_index + 1 >= argc) {
                std::cerr << "Missing page replacement policy." << std::endl;
                return 1;
            }

            policy = argv[++program_index];

            if (policy != "fifo" && policy != "lru" &&
                policy != "clock" && policy != "lfu") {
                std::cerr << "Invalid page replacement policy." << std::endl;
                return 1;
            }
        }
        else if (arg == "-v") {
            verbose = true;
        }
        else {
            break;
        }

        program_index++;
    }

    if (program_index >= argc) {
        std::cerr << "Missing executable name." << std::endl;
        return 1;
    }
//orignial continue
    pid_t ch_pid = fork();

    if (ch_pid == 0) {
        // Tell parent to trace this process
        ptrace(static_cast<__ptrace_request>(PTRACE_TRACEME), getpid(), nullptr, nullptr);
        raise(SIGSTOP); // stop myself so the parent can start tracing
	execvp(argv[program_index], &argv[program_index]);    
    } else {
        struct user_regs_struct regs;
        unsigned long long mem_addr;
        unsigned long long page_num;
        unsigned long long previous_page = 0;
        long page_size = sysconf(_SC_PAGESIZE);
        unsigned long long ref_count = 0;
        int status;
        bool first_page = true;

        // Wait for the child to stop before starting to trace its system calls
        waitpid(ch_pid, &status, 0);

        ptrace(static_cast<__ptrace_request>(PTRACE_SETOPTIONS), ch_pid, nullptr, (void*)PTRACE_O_TRACEEXEC);

        ptrace(static_cast<__ptrace_request>(PTRACE_CONT), ch_pid, nullptr, nullptr);
        waitpid(ch_pid, &status, 0);

        // Start tracing to the next instruction of the child process
        while(true) {
            if (!WIFSTOPPED(status) || WSTOPSIG(status) != SIGTRAP)
                break;

            // Get information about the current instruction
            if (ptrace(static_cast<__ptrace_request>(PTRACE_GETREGS), ch_pid, nullptr, &regs) == -1)
                break;

            mem_addr = regs.rip;
            page_num = mem_addr / page_size;
            ref_count++;

            if (verbose || first_page || page_num != previous_page) {
                std::cout << "[" << ref_count << "] At: "
                          << std::hex << mem_addr;

                if (first_page || page_num != previous_page)
                    std::cout << " Page: " << page_num;

                std::cout << std::dec << std::endl;
            }

            previous_page = page_num;
            first_page = false;

            // Continue tracing to the next instruction of the child process
            if (ptrace(static_cast<__ptrace_request>(PTRACE_SINGLESTEP), ch_pid, nullptr, nullptr) == -1)
                break;

            pid_t who = waitpid(ch_pid, &status, 0);

            if (who == -1 || WIFEXITED(status) || WIFSIGNALED(status))
                break;
        }
        std::cout << "From Parent" << std::endl;
    }

    return 0;
}
