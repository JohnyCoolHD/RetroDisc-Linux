#pragma once

#include "context.hpp"

#include <filesystem>
#include <string>
#include <vector>


namespace runtime_internal
{

/*
    ================================================================
    ENVIRONMENT
    ================================================================
*/

bool validEnvironmentName(
    const std::string& name
);


/*
    Variables owned by RetroDisc. config.json can never replace them:
    they are what redirects the saves into the persistent directory.
*/
bool isOwnedEnvironmentName(
    const std::string& name
);


// {gamedir} {datapath} {home}
std::string expandPlaceholders(
    const std::string& value,
    const Context& ctx
);


/*
    Creates <persistent>/home (+ .config, .local/share, .local/state)
    and the cache directory outside the persistent directory.
*/
bool prepareHome(
    Context& ctx
);


// Result entries have the form "KEY=VALUE".
bool buildEnvironment(
    const Context& ctx,
    std::vector<std::string>& output
);


/*
    ================================================================
    PROCESS
    ================================================================

    Starts the executable, waits for it AND for every process it
    left behind, and returns its exit code (128+N when killed by
    signal N, -1 when it could not be started).
*/

int runProcess(
    const std::filesystem::path& executable,
    const std::filesystem::path& workingDirectory,
    const std::vector<std::string>& arguments,
    const std::vector<std::string>& environment
);

} // namespace runtime_internal
