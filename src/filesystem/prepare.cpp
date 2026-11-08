#include "filesystem_internal.hpp"
#include "filesystem.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>

#include <unistd.h>


/*
    ================================================================
    PREPARE FILESYSTEM
    ================================================================
*/

bool prepareFilesystem(
    Context& ctx
)
{
    if(ctx.executable.empty())
    {
        std::cerr
            << "Executable path in manifest is empty."
            << std::endl;

        return false;
    }

    if(ctx.persistentDirectory.empty())
    {
        std::cerr
            << "Persistent directory was not resolved."
            << std::endl;

        return false;
    }


    /*
        ============================================================
        GAME DIRECTORY (lowerdir)
        ============================================================
    */

    ctx.gameDirectory =
        ctx.root /
        "gamedata";

    {
        std::error_code ec;

        const auto status =
            std::filesystem::symlink_status(
                ctx.gameDirectory,
                ec
            );

        if(
            ec ||
            !std::filesystem::is_directory(status)
        )
        {
            std::cerr
                << "GameData directory does not exist:"
                << std::endl
                << "    "
                << ctx.gameDirectory
                << std::endl;

            return false;
        }
    }


    /*
        ============================================================
        EXECUTABLE
        ============================================================

        The manifest may say "gamedata/game.x86_64" or just
        "game.x86_64". Stored relative to gamedata/.
    */

    std::string executable =
        std::filesystem::path(
            ctx.executable
        )
            .lexically_normal()
            .generic_string();

    const std::string prefix =
        "gamedata/";

    if(executable.rfind(prefix, 0) == 0)
    {
        executable =
            executable.substr(
                prefix.size()
            );
    }

    while(
        !executable.empty() &&
        executable.front() == '/'
    )
    {
        executable.erase(
            executable.begin()
        );
    }

    if(
        executable.empty() ||
        executable == ".." ||
        executable.rfind("../", 0) == 0
    )
    {
        std::cerr
            << "Executable must be inside gamedata/."
            << std::endl;

        return false;
    }

    ctx.executable =
        executable;


    /*
        ============================================================
        OVERLAY PATHS
        ============================================================

            <persistent>/gamedata        upper
            <persistent>/work_<pid>      work (same filesystem!)
            /tmp/RetroDisc_<pid>         merged
    */

    ctx.gameOverlayUpperDirectory =
        ctx.persistentDirectory /
        "gamedata";

    const std::string pid =
        std::to_string(
            getpid()
        );

    ctx.mergedDirectory =
        std::filesystem::path("/tmp") /
        (
            "RetroDisc_" +
            pid
        );

    removeEmptyWorkDirectories(
        ctx.persistentDirectory
    );

    ctx.overlayWorkDirectory =
        ctx.persistentDirectory /
        (
            "work_" +
            pid
        );

    try
    {
        std::filesystem::create_directories(
            ctx.gameOverlayUpperDirectory
        );

        std::filesystem::create_directories(
            ctx.mergedDirectory
        );

        std::filesystem::create_directories(
            ctx.overlayWorkDirectory
        );
    }
    catch(const std::exception& e)
    {
        std::cerr
            << "Could not create filesystem directories:"
            << std::endl
            << e.what()
            << std::endl;

        return false;
    }


    /*
        ============================================================
        DIRECTORY STRUCTURE
        ============================================================

        Pre-creating all directories in the upper avoids EXDEV
        errors when a game renames directories inside the overlay.
    */

    std::cout
        << "Replicating GameData directory structure..."
        << std::endl;

    if(!replicateDirectoryStructure(
        ctx.gameDirectory,
        ctx.gameOverlayUpperDirectory
    ))
    {
        return false;
    }

    ctx.overlayMounted =
        false;

    std::cout
        << "GameData: "
        << ctx.gameDirectory
        << std::endl;

    std::cout
        << "Game overlay upper: "
        << ctx.gameOverlayUpperDirectory
        << std::endl;

    std::cout
        << "Temporary game mount: "
        << ctx.mergedDirectory
        << std::endl;

    std::cout
        << "Executable: "
        << ctx.executable
        << std::endl;

    return mountOverlay(ctx);
}
