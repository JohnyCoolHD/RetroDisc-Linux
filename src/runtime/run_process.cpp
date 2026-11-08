#include "runtime_internal.hpp"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>


namespace
{

volatile sig_atomic_t gChild = 0;


/*
    SIGTERM / SIGHUP / SIGQUIT reach RetroDisc only (for example
    when the launcher closes it). Pass them on to the game.
    RetroDisc itself keeps running until the game is gone, so that
    the overlay is always cleaned up.
*/
void forwardSignal(
    int signalNumber
)
{
    if(gChild > 0)
    {
        kill(
            static_cast<pid_t>(gChild),
            signalNumber
        );
    }
}


/*
    Ctrl+C in a terminal reaches the game directly (same process
    group). RetroDisc must not die from it, so it gets a handler.
    A handler, not SIG_IGN: SIG_IGN would be inherited by the game.
*/
void doNothing(
    int
)
{
}

} // namespace


namespace runtime_internal
{

/*
    ================================================================
    RUN PROCESS
    ================================================================

    Why subreaper:

        Many games start through a launcher script or a launcher
        process that exits while the real game keeps running.
        Waiting only for the first process would unmount the overlay
        under a running game.

        With PR_SET_CHILD_SUBREAPER, every orphaned descendant is
        re-parented to RetroDisc, so waitpid(-1) returns ECHILD only
        when really everything has exited.

    IMPORTANT:

        The subreaper flag is set HERE, after the overlay is mounted.
        The fuse-overlayfs daemon is a background process that stays
        alive until unmount. If RetroDisc were its subreaper, the
        wait loop below would wait for it forever.
*/

int runProcess(
    const std::filesystem::path& executable,
    const std::filesystem::path& workingDirectory,
    const std::vector<std::string>& arguments,
    const std::vector<std::string>& environment
)
{
    /*
        ============================================================
        ARGV / ENVP
        ============================================================
    */

    const std::string executableText =
        executable.string();

    std::vector<char*> argv;

    argv.push_back(
        const_cast<char*>(
            executableText.c_str()
        )
    );

    for(const auto& argument : arguments)
    {
        argv.push_back(
            const_cast<char*>(
                argument.c_str()
            )
        );
    }

    argv.push_back(nullptr);

    std::vector<char*> envp;

    for(const auto& entry : environment)
    {
        envp.push_back(
            const_cast<char*>(
                entry.c_str()
            )
        );
    }

    envp.push_back(nullptr);


    /*
        ============================================================
        SUBREAPER
        ============================================================
    */

    if(prctl(
        PR_SET_CHILD_SUBREAPER,
        1,
        0,
        0,
        0
    ) != 0)
    {
        std::perror(
            "prctl(PR_SET_CHILD_SUBREAPER)"
        );

        return -1;
    }


    /*
        ============================================================
        SIGNALS
        ============================================================

        Block them around fork() so that none can arrive before
        gChild is set.
    */

    struct sigaction forward;
    std::memset(&forward, 0, sizeof(forward));
    forward.sa_handler = forwardSignal;
    sigemptyset(&forward.sa_mask);

    struct sigaction nothing;
    std::memset(&nothing, 0, sizeof(nothing));
    nothing.sa_handler = doNothing;
    sigemptyset(&nothing.sa_mask);

    sigaction(SIGTERM, &forward, nullptr);
    sigaction(SIGHUP,  &forward, nullptr);
    sigaction(SIGQUIT, &forward, nullptr);
    sigaction(SIGINT,  &nothing, nullptr);

    sigset_t blocked;
    sigset_t previous;

    sigemptyset(&blocked);
    sigaddset(&blocked, SIGTERM);
    sigaddset(&blocked, SIGHUP);
    sigaddset(&blocked, SIGQUIT);

    sigprocmask(
        SIG_BLOCK,
        &blocked,
        &previous
    );

    std::cout.flush();
    std::cerr.flush();


    /*
        ============================================================
        START
        ============================================================
    */

    const pid_t child =
        fork();

    if(child < 0)
    {
        std::perror("fork");

        sigprocmask(
            SIG_SETMASK,
            &previous,
            nullptr
        );

        return -1;
    }

    if(child == 0)
    {
        /*
            The signal mask survives exec, so restore it. Handlers
            are reset to default by exec automatically.
        */
        sigprocmask(
            SIG_SETMASK,
            &previous,
            nullptr
        );

        if(chdir(workingDirectory.c_str()) != 0)
        {
            std::perror(
                "chdir"
            );

            _exit(126);
        }

        execve(
            executableText.c_str(),
            argv.data(),
            envp.data()
        );

        std::perror(
            "execve"
        );

        _exit(
            errno == ENOENT
                ? 127
                : 126
        );
    }

    gChild =
        child;

    sigprocmask(
        SIG_SETMASK,
        &previous,
        nullptr
    );


    /*
        ============================================================
        WAIT FOR THE GAME AND EVERYTHING IT LEFT BEHIND
        ============================================================
    */

    int result = -1;

    for(;;)
    {
        int status = 0;

        const pid_t finished =
            waitpid(
                -1,
                &status,
                0
            );

        if(finished == -1)
        {
            if(errno == EINTR)
            {
                continue;
            }

            /*
                ECHILD: no children and no re-parented descendants
                are left. The game is completely gone.
            */
            break;
        }

        if(finished == child)
        {
            if(WIFEXITED(status))
            {
                result =
                    WEXITSTATUS(status);
            }
            else if(WIFSIGNALED(status))
            {
                result =
                    128 +
                    WTERMSIG(status);
            }

            gChild = 0;
        }
    }

    return result;
}

} // namespace runtime_internal
