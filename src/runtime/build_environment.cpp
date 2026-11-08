#include "runtime_internal.hpp"
#include "context.hpp"

#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <system_error>
#include <vector>

#include <unistd.h>


extern char** environ;


namespace runtime_internal
{

/*
    ================================================================
    BUILD ENVIRONMENT
    ================================================================

    Order:

        1. environment of the real session
        2. environment from config.json
        3. variables owned by RetroDisc (always win)

    ALL four XDG variables are set explicitly. Setting only HOME is
    not enough: when the session already exports XDG_DATA_HOME,
    XDG-aware programs ignore HOME and keep writing into the real
    home.
*/

bool buildEnvironment(
    const Context& ctx,
    std::vector<std::string>& output
)
{
    std::map<
        std::string,
        std::string
    > environment;


    /*
        ============================================================
        SESSION
        ============================================================
    */

    for(
        char** entry = environ;
        entry != nullptr && *entry != nullptr;
        ++entry
    )
    {
        const std::string text =
            *entry;

        const auto position =
            text.find('=');

        if(
            position == std::string::npos ||
            position == 0
        )
        {
            continue;
        }

        environment[
            text.substr(0, position)
        ] =
            text.substr(position + 1);
    }


    /*
        ============================================================
        CONFIG
        ============================================================
    */

    for(const auto& [key, value] : ctx.environment)
    {
        if(isOwnedEnvironmentName(key))
        {
            std::cerr
                << "Ignoring "
                << key
                << " from config.json (owned by RetroDisc)."
                << std::endl;

            continue;
        }

        if(!validEnvironmentName(key))
        {
            std::cerr
                << "Invalid environment variable name:"
                << std::endl
                << "    "
                << key
                << std::endl;

            return false;
        }

        environment[key] =
            expandPlaceholders(
                value,
                ctx
            );
    }


    /*
        ============================================================
        OWNED BY RETRODISC
        ============================================================
    */

    environment["HOME"] =
        ctx.homeDirectory.string();

    environment["XDG_CONFIG_HOME"] =
        (ctx.homeDirectory / ".config").string();

    environment["XDG_DATA_HOME"] =
        (ctx.homeDirectory / ".local" / "share").string();

    environment["XDG_STATE_HOME"] =
        (ctx.homeDirectory / ".local" / "state").string();

    environment["XDG_CACHE_HOME"] =
        ctx.cacheDirectory.string();


    /*
        ============================================================
        X11 AUTHORITY
        ============================================================

        Without XAUTHORITY, X11 clients look for ~/.Xauthority.
        HOME now points elsewhere, so point them at the real file.
    */

    if(environment.find("XAUTHORITY") == environment.end())
    {
        const auto authority =
            ctx.realHome /
            ".Xauthority";

        std::error_code ec;

        if(std::filesystem::exists(authority, ec))
        {
            environment["XAUTHORITY"] =
                authority.string();
        }
    }


    /*
        ============================================================
        JAVA
        ============================================================

        The JVM takes user.home from the passwd entry, not from
        HOME. Quotes are understood by JAVA_TOOL_OPTIONS.
    */

    {
        std::string option =
            "-Duser.home=" +
            ctx.homeDirectory.string();

        if(option.find(' ') != std::string::npos)
        {
            option =
                "\"" +
                option +
                "\"";
        }

        auto& options =
            environment["JAVA_TOOL_OPTIONS"];

        if(!options.empty())
        {
            options += " ";
        }

        options += option;
    }


    output.clear();

    for(const auto& [key, value] : environment)
    {
        output.push_back(
            key +
            "=" +
            value
        );
    }

    return true;
}

} // namespace runtime_internal
