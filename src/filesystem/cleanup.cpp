#include "filesystem_internal.hpp"
#include "filesystem.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>


namespace
{

/*
    The overlay is only unmounted after the game and all of its
    child processes have exited. A short retry still helps when
    the kernel needs a moment to release the mount.
*/
bool unmountWithRetry(
    const std::filesystem::path& path
)
{
    for(int attempt = 0; attempt < 5; ++attempt)
    {
        if(unmountPath(path))
        {
            return true;
        }

        std::this_thread::sleep_for(
            std::chrono::milliseconds(250)
        );
    }

    return false;
}

} // namespace


/*
    ================================================================
    CLEANUP FILESYSTEM
    ================================================================
*/

bool cleanupFilesystem(
    Context& ctx
)
{
    bool success = true;

    if(ctx.overlayMounted)
    {
        std::cout
            << "Unmounting game overlay..."
            << std::endl;

        if(!unmountWithRetry(
            ctx.mergedDirectory
        ))
        {
            std::cerr
                << "Could not unmount game overlay:"
                << std::endl
                << "    "
                << ctx.mergedDirectory
                << std::endl;

            success = false;
        }
        else
        {
            ctx.overlayMounted = false;
        }
    }

    /*
        Never remove the temporary directories while the overlay
        is still mounted: the upper layer is reachable through it.
    */
    if(!ctx.overlayMounted)
    {
        removeDirectory(
            ctx.mergedDirectory
        );

        removeDirectory(
            ctx.overlayWorkDirectory
        );
    }

    if(ctx.overlayMounted)
    {
        success = false;
    }

    return success;
}


bool cleanup(
    Context& ctx
)
{
    return cleanupFilesystem(ctx);
}
