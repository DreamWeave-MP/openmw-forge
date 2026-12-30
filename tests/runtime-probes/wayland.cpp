#include <cstdlib>
#include <cstdio>
#include <csignal>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc < 2)
        return 2;
    char runtime[] = "/tmp/forge-wayland-XXXXXX";
    if (!mkdtemp(runtime) || setenv("XDG_RUNTIME_DIR", runtime, 1) != 0
        || setenv("WAYLAND_DISPLAY", "forge-audit", 1) != 0)
        return 1;

    const pid_t compositor = fork();
    if (compositor == 0)
    {
        execlp("weston", "weston", "--backend=headless-backend.so", "--use-pixman",
            "--socket=forge-audit", "--idle-time=0", static_cast<char*>(nullptr));
        _exit(127);
    }
    if (compositor < 0)
        return 1;

    const auto socket = std::string(runtime) + "/forge-audit";
    int status = 0;
    bool ready = false;
    for (int round = 0; round < 100; ++round)
    {
        if (waitpid(compositor, &status, WNOHANG) == compositor)
            return std::fprintf(stderr, "Weston exited before opening its socket\n"), 1;
        if (access(socket.c_str(), F_OK) == 0)
        {
            ready = true;
            break;
        }
        usleep(100000);
    }

    int code = 1;
    if (ready)
    {
        const pid_t probe = fork();
        if (probe == 0)
        {
            execv(argv[1], argv + 1);
            _exit(127);
        }
        if (probe > 0 && waitpid(probe, &status, 0) == probe && WIFEXITED(status))
            code = WEXITSTATUS(status);
    }
    kill(compositor, SIGTERM);
    waitpid(compositor, &status, 0);
    return code;
}
