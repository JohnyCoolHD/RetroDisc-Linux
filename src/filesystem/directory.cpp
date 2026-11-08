#include "filesystem_internal.hpp"

#include <cerrno>
#include <csignal>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include <sys/types.h>


/*
    ================================================================
    REMOVE DIRECTORY
    ================================================================
*/

bool removeDirectory(
    const std::filesystem::path& path
)
{
    if(path.empty())
    {
        return true;
    }

    std::error_code ec;

    /*
        Use symlink_status here.

        std::filesystem::exists() follows symlinks and can therefore
        itself encounter a broken/recursive symlink.
    */

    const auto status =
        std::filesystem::symlink_status(
            path,
            ec
        );

    if(ec)
    {
        return true;
    }

    if(
        std::filesystem::is_symlink(status) ||
        std::filesystem::is_regular_file(status)
    )
    {
        std::filesystem::remove(
            path,
            ec
        );

        return !ec;
    }

    if(
        !std::filesystem::is_directory(status)
    )
    {
        return true;
    }

    std::filesystem::remove_all(
        path,
        ec
    );

    if(ec)
    {
        std::cerr
            << "Could not remove:"
            << std::endl
            << "    "
            << path
            << std::endl
            << "    "
            << ec.message()
            << std::endl;

        return false;
    }

    return true;
}


/*
    ================================================================
    REMOVE EMPTY WORK DIRECTORIES
    ================================================================

    The game overlay work directory lives next to gamedata:

        <datapath>/
        ├── gamedata/
        └── work_<pid>/

    It is removed when the game exits. If a launch was killed, the
    directory stays behind. At startup, all stale work directories
    which are empty (only empty subdirectories, no files) are removed.

    Directories of still running launches are never touched.
*/

namespace
{

bool containsOnlyDirectories(
    const std::filesystem::path& directory
)
{
    std::error_code ec;

    std::filesystem::directory_iterator iterator(
        directory,
        ec
    );

    if(ec)
    {
        return false;
    }

    for(
        ;
        iterator != std::filesystem::directory_iterator();
        iterator.increment(ec)
    )
    {
        if(ec)
        {
            return false;
        }

        std::error_code statusError;

        // symlink_status: a symlink counts as content, it is never followed.
        const auto status =
            iterator->symlink_status(
                statusError
            );

        if(
            statusError ||
            !std::filesystem::is_directory(status)
        )
        {
            return false;
        }

        if(!containsOnlyDirectories(
            iterator->path()
        ))
        {
            return false;
        }
    }

    return !ec;
}


// "work_1234" (or the old "RetroDiscWork_1234") -> 1234
bool parseWorkDirectoryPid(
    const std::string& name,
    long& pid
)
{
    const std::string prefixes[] =
    {
        "work_",
        "RetroDiscWork_"
    };

    for(const auto& prefix : prefixes)
    {
        if(name.rfind(prefix, 0) != 0)
        {
            continue;
        }

        const std::string number =
            name.substr(prefix.size());

        if(
            number.empty() ||
            number.size() > 10 ||
            number.find_first_not_of("0123456789") != std::string::npos
        )
        {
            return false;
        }

        pid = std::stol(number);

        return true;
    }

    return false;
}


bool processIsRunning(
    long pid
)
{
    if(pid <= 0)
    {
        return false;
    }

    if(kill(static_cast<pid_t>(pid), 0) == 0)
    {
        return true;
    }

    return errno == EPERM;
}

} // namespace


void removeEmptyWorkDirectories(
    const std::filesystem::path& parent
)
{
    std::error_code ec;

    std::filesystem::directory_iterator iterator(
        parent,
        ec
    );

    if(ec)
    {
        return;
    }

    std::vector<std::filesystem::path> stale;

    for(
        ;
        iterator != std::filesystem::directory_iterator();
        iterator.increment(ec)
    )
    {
        if(ec)
        {
            break;
        }

        long pid = 0;

        if(!parseWorkDirectoryPid(
            iterator->path().filename().string(),
            pid
        ))
        {
            continue;
        }

        std::error_code statusError;

        const auto status =
            iterator->symlink_status(
                statusError
            );

        if(
            statusError ||
            !std::filesystem::is_directory(status)
        )
        {
            continue;
        }

        if(processIsRunning(pid))
        {
            continue;
        }

        if(!containsOnlyDirectories(
            iterator->path()
        ))
        {
            continue;
        }

        stale.push_back(
            iterator->path()
        );
    }

    // Erst nach dem Durchlaufen löschen, nicht während der Iteration.
    for(const auto& path : stale)
    {
        std::cout
            << "Removing empty work directory: "
            << path
            << std::endl;

        removeDirectory(path);
    }
}


/*
    ================================================================
    REPLICATE DIRECTORY STRUCTURE
    ================================================================

    IMPORTANT:

    Never use std::filesystem::relative() here.

    std::filesystem::relative() may resolve symlinks.

    Wine/game installations can contain valid symlinks and, in the
    damaged-prefix case, recursive symlinks.

    We therefore calculate the path purely lexically.
*/

bool replicateDirectoryStructure(
    const std::filesystem::path& source,
    const std::filesystem::path& destination
)
{
    std::error_code ec;

    const auto sourceStatus =
        std::filesystem::symlink_status(
            source,
            ec
        );

    if(
        ec ||
        !std::filesystem::is_directory(
            sourceStatus
        )
    )
    {
        std::cerr
            << "Source directory does not exist:"
            << std::endl
            << "    "
            << source
            << std::endl;

        return false;
    }


    try
    {
        std::filesystem::create_directories(
            destination
        );


        for(
            const auto& entry :
            std::filesystem::recursive_directory_iterator(
                source,
                std::filesystem::directory_options::
                    skip_permission_denied
            )
        )
        {
            std::error_code entryError;

            const auto status =
                entry.symlink_status(
                    entryError
                );

            if(entryError)
            {
                std::cerr
                    << "Could not inspect directory entry:"
                    << std::endl
                    << "    "
                    << entry.path()
                    << std::endl
                    << "    "
                    << entryError.message()
                    << std::endl;

                return false;
            }


            /*
                Only replicate real directories.

                Symlinks are deliberately ignored because this
                function creates only the upper directory structure.
            */

            if(
                !std::filesystem::is_directory(status)
            )
            {
                continue;
            }


            /*
                PURELY LEXICAL RELATIVE PATH.

                This does NOT follow symlinks.
            */

            const auto relative =
                entry.path().lexically_relative(
                    source
                );


            if(
                relative.empty() ||
                relative == "."
            )
            {
                continue;
            }


            const auto target =
                destination /
                relative;


            std::filesystem::create_directories(
                target
            );
        }
    }
    catch(const std::exception& e)
    {
        std::cerr
            << "Could not replicate GameData directory structure:"
            << std::endl
            << "    "
            << e.what()
            << std::endl;

        return false;
    }


    return true;
}