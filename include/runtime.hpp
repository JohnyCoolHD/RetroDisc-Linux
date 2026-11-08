#pragma once

#include "context.hpp"


/*
    Starts the native Linux game inside the mounted overlay,
    waits for it AND all of its child processes, then unmounts.
*/
bool launchGame(
    Context& ctx
);
