#pragma once

#include "context.hpp"


bool loadManifest(
    Context& ctx
);


/*
    Sets ctx.realHome and ctx.persistentDirectory.
    Needs the game id from the manifest.
*/
bool resolvePersistentDirectory(
    Context& ctx
);


bool loadConfig(
    Context& ctx
);
