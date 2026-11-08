#include "main_internal.hpp"
#include "context.hpp"
#include "config.hpp"
#include "filesystem.hpp"
#include "runtime.hpp"
#include "discord.hpp"

#include <exception>
#include <filesystem>
#include <iostream>


using namespace main_internal;


/*
    ================================================================
    MAIN
    ================================================================
*/

int main(
    int argc,
    char* argv[]
)
{
    Context ctx;

    DiscordPresence discord;


    /*
        ============================================================
        COMMAND LINE
        ============================================================
    */

    if(!parseCommandLine(
        argc,
        argv,
        ctx
    ))
    {
        return 1;
    }


    /*
        ============================================================
        RETRODISC ROOT
        ============================================================

        /proc/self/exe also works when RetroDisc was started via
        PATH or a symlink (argv[0] would not).
    */

    try
    {
        ctx.root =
            std::filesystem::read_symlink(
                "/proc/self/exe"
            ).parent_path();
    }
    catch(const std::exception&)
    {
        try
        {
            ctx.root =
                std::filesystem::canonical(
                    argv[0]
                ).parent_path();
        }
        catch(const std::exception& e)
        {
            std::cerr
                << "Could not determine executable directory:"
                << std::endl
                << e.what()
                << std::endl;

            return 1;
        }
    }

    std::cout
        << "RetroDisc Root: "
        << ctx.root
        << std::endl;


    /*
        ============================================================
        GAMEDATA
        ============================================================
    */

    if(!std::filesystem::is_directory(
        ctx.root /
        "gamedata"
    ))
    {
        std::cerr
            << "GameData directory was not found:"
            << std::endl
            << "    "
            << ctx.root / "gamedata"
            << std::endl;

        return 1;
    }


    /*
        ============================================================
        MANIFEST
        ============================================================
    */

    if(!loadManifest(ctx))
    {
        std::cerr
            << "Failed to load manifest."
            << std::endl;

        return 1;
    }

    setProcessName(
        ctx.gameName
    );


    /*
        ============================================================
        PERSISTENT DIRECTORY + CONFIG
        ============================================================
    */

    if(!resolvePersistentDirectory(ctx))
    {
        return 1;
    }

    if(!loadConfig(ctx))
    {
        std::cerr
            << "Failed to load config."
            << std::endl;

        return 1;
    }


    /*
        ============================================================
        GAME FILESYSTEM
        ============================================================
    */

    if(!prepareFilesystem(ctx))
    {
        std::cerr
            << "Filesystem preparation failed."
            << std::endl;

        cleanup(ctx);

        return 1;
    }


    /*
        ============================================================
        DISCORD RICH PRESENCE
        ============================================================

        A failure here must never prevent the game from starting.
    */

    if(discord.connect(
        DISCORD_APPLICATION_ID
    ))
    {
        if(!discord.setActivity(
            ctx.gameName,
            ctx.gameId
        ))
        {
            discord.disconnect();
        }
    }


    /*
        ============================================================
        LAUNCH
        ============================================================
    */

    if(!launchGame(ctx))
    {
        std::cerr
            << "Game launch failed."
            << std::endl;

        discord.clearActivity();
        discord.disconnect();

        cleanup(ctx);

        return 1;
    }

    discord.clearActivity();
    discord.disconnect();

    if(!cleanup(ctx))
    {
        return 1;
    }

    return 0;
}
