#pragma once

#include "context.hpp"


/*
    ================================================================
    GAME FILESYSTEM OVERLAY
    ================================================================

    lowerdir:
        <root>/gamedata                    (read-only "disc")

    upperdir:
        <persistent>/gamedata

    workdir:
        <persistent>/work_<pid>            (same filesystem as upperdir)

    merged:
        /tmp/RetroDisc_<pid>
*/

bool prepareFilesystem(
    Context& ctx
);


bool mountOverlay(
    Context& ctx
);


bool cleanupFilesystem(
    Context& ctx
);


bool cleanup(
    Context& ctx
);
