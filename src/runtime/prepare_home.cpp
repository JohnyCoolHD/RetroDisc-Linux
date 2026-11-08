#include "runtime_internal.hpp"
#include "context.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>


namespace runtime_internal
{

/*
    ================================================================
    PREPARE HOME
    ================================================================

        <persistent>/home/                 HOME
        <persistent>/home/.config          XDG_CONFIG_HOME
        <persistent>/home/.local/share     XDG_DATA_HOME
        <persistent>/home/.local/state     XDG_STATE_HOME

    The cache goes to the local drive, never onto the memory card.
*/

bool prepareHome(
    Context& ctx
)
{
    ctx.homeDirectory =
        ctx.persistentDirectory /
        "home";

    std::filesystem::path cacheBase =
        ctx.realHome /
        ".cache";

    const char* cacheHome =
        std::getenv("XDG_CACHE_HOME");

    if(
        cacheHome != nullptr &&
        *cacheHome != '\0' &&
        std::filesystem::path(cacheHome).is_absolute()
    )
    {
        cacheBase =
            std::filesystem::path(cacheHome);
    }

    ctx.cacheDirectory =
        cacheBase /
        "RetroDisc" /
        "linux" /
        ctx.gameId;

    try
    {
        std::filesystem::create_directories(
            ctx.homeDirectory
        );

        std::filesystem::create_directories(
            ctx.homeDirectory / ".config"
        );

        std::filesystem::create_directories(
            ctx.homeDirectory / ".local" / "share"
        );

        std::filesystem::create_directories(
            ctx.homeDirectory / ".local" / "state"
        );

        std::filesystem::create_directories(
            ctx.cacheDirectory
        );
    }
    catch(const std::exception& e)
    {
        std::cerr
            << "Could not create home directories:"
            << std::endl
            << e.what()
            << std::endl;

        return false;
    }

    return true;
}

} // namespace runtime_internal
