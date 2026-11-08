#include "config.hpp"

#include "context.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>


/*
    ================================================================
    RESOLVE PERSISTENT DIRECTORY
    ================================================================

    Without --datapath:

        ~/Games/RetroDisc/linux/<gameId>/

    With --datapath:

        <datapath>/        (the complete persistent directory)
*/

bool resolvePersistentDirectory(
    Context& ctx
)
{
    const char* home =
        std::getenv("HOME");

    if(
        home == nullptr ||
        *home == '\0'
    )
    {
        std::cerr
            << "HOME is not set."
            << std::endl;

        return false;
    }

    ctx.realHome =
        std::filesystem::path(home);

    if(!ctx.dataPath.empty())
    {
        ctx.persistentDirectory =
            ctx.dataPath;
    }
    else
    {
        ctx.persistentDirectory =
            ctx.realHome /
            "Games" /
            "RetroDisc" /
            "linux" /
            ctx.gameId;
    }

    std::cout
        << "Persistent data:"
        << std::endl
        << "    "
        << ctx.persistentDirectory
        << std::endl;

    return true;
}
