#include "config.hpp"

#include "context.hpp"

#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>


using json = nlohmann::json;


namespace
{

/*
    The game id becomes a directory name:

        ~/Games/RetroDisc/linux/<gameId>

    It must therefore never contain a path separator or "..".
*/
bool validGameId(
    const std::string& id
)
{
    if(
        id.empty() ||
        id == "." ||
        id == ".."
    )
    {
        return false;
    }

    for(const char c : id)
    {
        const bool allowed =
            c == '_' ||
            c == '-' ||
            c == '.' ||
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9');

        if(!allowed)
        {
            return false;
        }
    }

    return true;
}

} // namespace


/*
    ================================================================
    LOAD MANIFEST
    ================================================================
*/

bool loadManifest(
    Context& ctx
)
{
    const auto path =
        ctx.root /
        "manifest.json";

    std::ifstream file(
        path
    );

    if(!file)
    {
        std::cerr
            << "Manifest not found:"
            << std::endl
            << "    "
            << path
            << std::endl;

        return false;
    }

    try
    {
        json data;

        file >>
            data;

        /*
            This is the Linux launcher. A manifest written for
            Wine/Proton needs the other RetroDisc.
        */
        const std::string runtime =
            data.value(
                "runtime",
                std::string("linux")
            );

        if(runtime != "linux")
        {
            std::cerr
                << "Manifest runtime is \""
                << runtime
                << "\", but this RetroDisc only runs native"
                << " Linux games (runtime \"linux\")."
                << std::endl;

            return false;
        }

        ctx.gameId =
            data.at("game")
                .at("id")
                .get<std::string>();

        ctx.gameName =
            data.at("game")
                .at("name")
                .get<std::string>();

        ctx.executable =
            data.at("game")
                .at("executable")
                .get<std::string>();
    }
    catch(const std::exception& e)
    {
        std::cerr
            << "Manifest error:"
            << std::endl
            << e.what()
            << std::endl;

        return false;
    }

    if(!validGameId(ctx.gameId))
    {
        std::cerr
            << "Manifest game id is empty or contains invalid"
            << " characters (allowed: A-Z a-z 0-9 . _ -)."
            << std::endl;

        return false;
    }

    if(ctx.gameName.empty())
    {
        std::cerr
            << "Manifest game name is empty."
            << std::endl;

        return false;
    }

    if(ctx.executable.empty())
    {
        std::cerr
            << "Manifest executable is empty."
            << std::endl;

        return false;
    }

    std::cout
        << "Game: "
        << ctx.gameName
        << std::endl;

    return true;
}
