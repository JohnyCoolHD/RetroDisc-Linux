#include "runtime_internal.hpp"
#include "runtime.hpp"
#include "filesystem.hpp"
#include "context.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include <unistd.h>


using namespace runtime_internal;


/*
    ================================================================
    LAUNCH GAME
    ================================================================
*/

bool launchGame(
    Context& ctx
)
{
    if(!ctx.overlayMounted)
    {
        std::cerr
            << "Game overlay is not mounted."
            << std::endl;

        return false;
    }


    /*
        ============================================================
        EXECUTABLE
        ============================================================
    */

    const auto executable =
        ctx.mergedDirectory /
        ctx.executable;

    std::error_code ec;

    const auto status =
        std::filesystem::status(
            executable,
            ec
        );

    if(
        ec ||
        !std::filesystem::is_regular_file(status)
    )
    {
        std::cerr
            << "Executable not found:"
            << std::endl
            << "    "
            << executable
            << std::endl;

        cleanupFilesystem(ctx);

        return false;
    }

    if(access(executable.c_str(), X_OK) != 0)
    {
        std::cerr
            << "Executable has no execute permission:"
            << std::endl
            << "    "
            << executable
            << std::endl
            << "Native Linux games need a filesystem with Unix"
            << " permissions (ext4, btrfs, ...), mounted without"
            << " noexec. FAT/exFAT/NTFS sticks usually do not work."
            << std::endl;

        cleanupFilesystem(ctx);

        return false;
    }


    /*
        ============================================================
        HOME + ENVIRONMENT
        ============================================================
    */

    if(!prepareHome(ctx))
    {
        cleanupFilesystem(ctx);

        return false;
    }

    std::vector<std::string> environment;

    if(!buildEnvironment(
        ctx,
        environment
    ))
    {
        cleanupFilesystem(ctx);

        return false;
    }

    std::vector<std::string> arguments;

    for(const auto& argument : ctx.arguments)
    {
        arguments.push_back(
            expandPlaceholders(
                argument,
                ctx
            )
        );
    }

    /*
        Most games expect their own folder as working directory.
    */
    const auto workingDirectory =
        executable.parent_path();


    /*
        ============================================================
        STATUS
        ============================================================
    */

    std::cout
        << std::endl
        << "================================================"
        << std::endl
        << "LINUX LAUNCH"
        << std::endl
        << "================================================"
        << std::endl;

    std::cout
        << "Executable:"
        << std::endl
        << "    "
        << executable
        << std::endl;

    std::cout
        << "Working directory:"
        << std::endl
        << "    "
        << workingDirectory
        << std::endl;

    std::cout
        << "HOME:"
        << std::endl
        << "    "
        << ctx.homeDirectory
        << std::endl;

    std::cout
        << "Cache (not on the memory card):"
        << std::endl
        << "    "
        << ctx.cacheDirectory
        << std::endl;

    std::cout
        << std::endl
        << "Launching..."
        << std::endl;


    /*
        ============================================================
        RUN
        ============================================================
    */

    const int result =
        runProcess(
            executable,
            workingDirectory,
            arguments,
            environment
        );


    /*
        ============================================================
        CLEANUP
        ============================================================

        runProcess() only returns after the game and ALL of its
        child processes are gone, so unmounting is safe now.
    */

    const bool cleanupResult =
        cleanupFilesystem(ctx);

    if(result == -1)
    {
        std::cerr
            << "Game could not be started."
            << std::endl;

        return false;
    }

    if(!cleanupResult)
    {
        return false;
    }

    if(result != 0)
    {
        std::cout
            << "Game exited with code "
            << result
            << "."
            << std::endl;

        return false;
    }

    return true;
}
