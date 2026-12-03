#include <iostream>
#include <iomanip>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/errno.h>
#include <sys/user.h>
#include <signal.h>
#include <string>
#include <memory>
#include <cstdlib>
#include <limits>

#include "PageReplacement.h"

int main(int argc, char* argv[]) {
    std::string policy = "fifo";
    size_t page_allocation = 10;
    bool verbose = false;
    bool quiet = false;
    int program_index = 1;

    // Read command-line arguments.
    while (program_index < argc) {
        std::string arg = argv[program_index];

        if (arg == "-p") {
            if (program_index + 1 >= argc) {
                std::cerr << "Missing page replacement policy." << std::endl;
                return 1;
            }

            policy = argv[++program_index];

            if (policy != "fifo" && policy != "lru" &&
                policy != "clock") {
                std::cerr << "Invalid page replacement policy." << std::endl;
                return 1;
            }
        }
        else if (arg == "-n") {
            if (program_index + 1 >= argc) {
                std::cerr << "Missing page allocation." << std::endl;
                return 1;
            }

            char* end;
            unsigned long long value = strtoull(argv[++program_index], &end, 10);

            if (*end != '\0' || value == 0 ||
                value > std::numeric_limits<size_t>::max()) {
                std::cerr << "Invalid page allocation." << std::endl;
                return 1;
            }

            page_allocation = static_cast<size_t>(value);
        }
        else if (arg == "-v") {
            verbose = true;
        }
        else if (arg == "-q") {
            quiet = true;
        }
        else if (arg == "--") {
            program_index++;
            break;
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

    // Create the selected page replacement policy.
    std::unique_ptr<PageReplacement> simulator =
        createPolicy(policy, page_allocation);

    if (!simulator) {
        std::cerr << "Could not create page replacement policy." << std::endl;
        return 1;
    }

    // Get the system's memory page size.
    long page_size = sysconf(_SC_PAGESIZE);

    if (page_size <= 0) {
        std::cerr << "Could not determine page size." << std::endl;
        return 1;
    }

    pid_t ch_pid = fork();

    if (ch_pid == -1) {
        perror("fork");
        return 1;
    }

    if (ch_pid == 0) {
        // Tell parent to trace this process
        if (ptrace(static_cast<__ptrace_request>(PTRACE_TRACEME),
                   0, nullptr, nullptr) == -1) {
            perror("PTRACE_TRACEME");
            _exit(1);
        }

        raise(SIGSTOP);

        execvp(argv[program_index], &argv[program_index]);

        perror("execvp");
        _exit(127);
    } else {
        struct user_regs_struct regs;
        unsigned long long mem_addr;
        unsigned long long page_num;
        unsigned long long previous_page = 0;
        unsigned long long ref_count = 0;
        unsigned long long page_faults = 0;
        int status;
        bool first_page = true;

        // Wait for the child to stop before starting to trace its instructions
        if (waitpid(ch_pid, &status, 0) == -1) {
            perror("waitpid");
            return 1;
        }

        if (!WIFSTOPPED(status)) {
            std::cerr << "Child did not stop correctly." << std::endl;
            return 1;
        }

        ptrace(static_cast<__ptrace_request>(PTRACE_SETOPTIONS),
               ch_pid, nullptr, (void*)PTRACE_O_TRACEEXEC);

        // Start the child process and wait for execvp to load the program.
        if (ptrace(static_cast<__ptrace_request>(PTRACE_CONT),
                   ch_pid, nullptr, nullptr) == -1) {
            perror("PTRACE_CONT");
            return 1;
        }

        if (waitpid(ch_pid, &status, 0) == -1) {
            perror("waitpid");
            return 1;
        }

        // Start tracing individual instructions.
        while (WIFSTOPPED(status)) {

            // Get information about the current instruction.
            if (ptrace(static_cast<__ptrace_request>(PTRACE_GETREGS),
                       ch_pid, nullptr, &regs) == -1) {
                perror("PTRACE_GETREGS");
                break;
            }

            mem_addr = regs.rip;
            page_num = mem_addr / page_size;
            ref_count++;

            // Simulate the memory reference.
            bool page_fault = simulator->access(page_num);

            if (page_fault) {
                page_faults++;
            }

            // Display memory tracing information.
            if (quiet) {
                if (page_fault) {
                    std::cout << "Page Fault #" << page_faults
                              << " at " << std::hex << mem_addr
                              << std::dec << std::endl;
                }
            }
            else {
                if (verbose || first_page || page_num != previous_page) {
                    std::cout << "[" << ref_count << "/"
                              << page_faults << "] at "
                              << std::hex << mem_addr;

                    if (first_page || page_num != previous_page) {
                        std::cout << " Page " << page_num;
                    }

                    std::cout << std::dec << std::endl;
                }
            }

            previous_page = page_num;
            first_page = false;

            // Continue tracing to the next instruction of the child process.
            int signal_to_deliver = WSTOPSIG(status);

            if (signal_to_deliver == SIGTRAP) {
                signal_to_deliver = 0;
            }

            if (ptrace(static_cast<__ptrace_request>(PTRACE_SINGLESTEP),
                       ch_pid, nullptr, (void*)(long)signal_to_deliver) == -1) {
                perror("PTRACE_SINGLESTEP");
                break;
            }

            pid_t who = waitpid(ch_pid, &status, 0);

            if (who == -1) {
                perror("waitpid");
                break;
            }

            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                break;
            }
        }

        // Print the final simulation report.
        double fault_percentage = 0.0;

        if (ref_count > 0) {
            fault_percentage =
                (static_cast<double>(page_faults) / ref_count) * 100.0;
        }

        std::cout << "\nPage Allocation: " << page_allocation
                  << ", RefCount: " << ref_count
                  << ", Page Faults: " << page_faults
                  << " (" << std::fixed << std::setprecision(4)
                  << fault_percentage << "%)" << std::endl;
    }

    return 0;
}
