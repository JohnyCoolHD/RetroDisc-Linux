#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>


struct Context
{
    /*
        ============================================================
        RELEASE
        ============================================================

        root:
            Directory of the RetroDisc executable
            (contains manifest.json and gamedata/).

        dataPath:
            Only set when --datapath was given.
    */

    std::filesystem::path root;

    std::filesystem::path dataPath;

    std::string gameId;
    std::string gameName;
    std::string executable;

    std::vector<
        std::string
    > arguments;

    std::map<
        std::string,
        std::string
    > environment;


    /*
        ============================================================
        PERSISTENT GAME DATA ("memory card")
        ============================================================

        Without --datapath:

            ~/Games/RetroDisc/linux/<gameId>/

        With --datapath:

            <datapath>/

        Layout:

            <persistent>/gamedata/     overlay upper (changes in the game folder)
            <persistent>/home/         HOME of the game
            <persistent>/work_<pid>/   temporary overlay work directory
    */

    std::filesystem::path persistentDirectory;


    /*
        ============================================================
        GAME FILESYSTEM
        ============================================================
    */

    std::filesystem::path gameDirectory;

    std::filesystem::path gameOverlayUpperDirectory;

    std::filesystem::path mergedDirectory;

    std::filesystem::path overlayWorkDirectory;

    bool overlayMounted = false;


    /*
        ============================================================
        LINUX USER
        ============================================================

        realHome:
            HOME of the real session (before the redirect).

        homeDirectory:
            <persistent>/home  -> becomes HOME for the game.

        cacheDirectory:
            Deliberately NOT inside the persistent directory,
            so that shader caches never end up on the memory card:

                $XDG_CACHE_HOME (or ~/.cache)/RetroDisc/linux/<gameId>
    */

    std::filesystem::path realHome;

    std::filesystem::path homeDirectory;

    std::filesystem::path cacheDirectory;
};
