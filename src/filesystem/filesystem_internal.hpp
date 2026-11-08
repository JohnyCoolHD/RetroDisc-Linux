#pragma once

#include <filesystem>
#include <string>


/*
    ================================================================
    COMMAND
    ================================================================
*/

std::string shellQuote(
    const std::string& value
);


bool runCommand(
    const std::string& command,
    bool showCommand = false
);


/*
    ================================================================
    MOUNT
    ================================================================
*/

bool unmountPath(
    const std::filesystem::path& path
);


bool isMounted(
    const std::filesystem::path& path
);


/*
    ================================================================
    DIRECTORY
    ================================================================
*/

bool removeDirectory(
    const std::filesystem::path& path
);


// Removes stale, empty work_<pid> directories (dead pid) inside <parent>.
void removeEmptyWorkDirectories(
    const std::filesystem::path& parent
);


bool replicateDirectoryStructure(
    const std::filesystem::path& source,
    const std::filesystem::path& destination
);
