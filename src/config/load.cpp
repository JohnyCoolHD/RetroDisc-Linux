#include "config.hpp"

#include "context.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <system_error>
#include <vector>

#include <nlohmann/json.hpp>


using json = nlohmann::json;


/*
    ================================================================
    LOAD CONFIG
    ================================================================

    config.json is optional. Search order:

        1. <persistent>/config.json     (belongs to the memory card)
        2. <root>/config.json           (shipped with the release)

    Format:

        {
            "launch": {
                "arguments": [ "-windowed" ]
            },
            "environment": {
                "SDL_VIDEODRIVER": "x11",
                "LD_LIBRARY_PATH": "{gamedir}/lib"
            }
        }

    Placeholders (environment values and arguments):

        {gamedir}   merged game directory
        {datapath}  persistent directory
        {home}      HOME of the game
*/

bool loadConfig(
    Context& ctx
)
{
    const std::filesystem::path candidates[] =
    {
        ctx.persistentDirectory / "config.json",
        ctx.root / "config.json"
    };

    std::filesystem::path path;

    for(const auto& candidate : candidates)
    {
        std::error_code ec;

        if(std::filesystem::is_regular_file(
            candidate,
            ec
        ))
        {
            path = candidate;

            break;
        }
    }

    if(path.empty())
    {
        std::cout
            << "No config.json found, using defaults."
            << std::endl;

        return true;
    }

    std::cout
        << "Config: "
        << path
        << std::endl;

    std::ifstream file(
        path
    );

    if(!file)
    {
        std::cerr
            << "Could not open config:"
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

        if(
            data.contains("launch") &&
            data["launch"].is_object()
        )
        {
            const auto& launch =
                data["launch"];

            if(
                launch.contains("arguments") &&
                launch["arguments"].is_array()
            )
            {
                ctx.arguments =
                    launch["arguments"]
                        .get<
                            std::vector<std::string>
                        >();
            }
        }

        if(
            data.contains("environment") &&
            data["environment"].is_object()
        )
        {
            ctx.environment =
                data["environment"]
                    .get<
                        std::map<
                            std::string,
                            std::string
                        >
                    >();
        }
    }
    catch(const std::exception& e)
    {
        std::cerr
            << "Config error:"
            << std::endl
            << e.what()
            << std::endl;

        return false;
    }

    return true;
}
