-- .luacheckrc for EmptyEpsilon EE-2024.12.08 scripts (SeriousProton Lua 5.3.1 sandbox).
-- Engine globals from REGISTER_SCRIPT_FUNCTION / REGISTER_SCRIPT_*CLASS in src/,
-- plus the sandbox whitelist in SeriousProton src/scriptInterface.cpp:98-116.

stds.ee_sandbox = {
    read_globals = {
        -- Base functions copied into every script environment (scriptInterface.cpp:112-116).
        "assert", "error", "getmetatable", "ipairs", "next", "pairs", "pcall",
        "rawequal", "rawget", "rawlen", "rawset", "select", "setmetatable",
        "tonumber", "tostring", "type", "xpcall", "_G",
        -- Only string, table and math are loaded (scriptInterface.cpp:98-109).
        string = {other_fields = true},
        table = {fields = {"concat", "insert", "move", "pack", "remove", "sort", "unpack"}},
        math = {fields = {
            "abs", "acos", "asin", "atan", "ceil", "cos", "deg", "exp", "tointeger", "floor",
            "fmod", "ult", "log", "max", "min", "modf", "rad", "random", "randomseed", "sin",
            "sqrt", "tan", "type", "pi", "huge", "maxinteger", "mininteger",
            -- Deprecated 5.2 functions SeriousProton re-enabled (libs/lua/lmathlib.c:301,373).
            "atan2", "cosh", "sinh", "tanh", "pow", "frexp", "ldexp", "log10",
        }},
    },
}

stds.ee_api = {
    read_globals = {
        -- Global functions (REGISTER_SCRIPT_FUNCTION[_NAMED]).
        "_", "addCommsReply", "addGMFunction", "addGMMessage", "allowNewPlayerShips",
        "areBeamShieldFrequenciesUsed", "clearGMFunctions", "commsSwitchToGM", "destroyScript",
        "fromJSON", "getActivePlayerShips", "getAllObjects", "getEEVersion", "getFactionInfo",
        "getGMSelection", "getGameLanguage", "getHackingDifficulty", "getHackingGames",
        "getObjectsInRadius", "getPlayerShip", "getScanningComplexity", "getScenarioSetting",
        "getScenarioTime", "getScenarioVariation", "getScienceDatabases", "getScriptStorage",
        "getSectorName", "globalMessage", "irandom", "isLongRangeRadarAllowed",
        "isPerSystemDamageUsed", "isTacticalRadarAllowed", "log", "onGMClick",
        "onNewPlayerShip", "pauseGame", "playSoundFile", "print", "queryScienceDatabase",
        "queryScienceDatabaseById", "random", "removeGMFunction", "require", "sectorToXY",
        "setBanner", "setCommsMessage", "setScenario", "shutdownGame", "toJSON", "traceback",
        "unpauseGame", "victory",
        -- Ours (src/gameGlobalInfo.cpp).
        "seabedChannel", "seabedCheckpoint", "seabedClear", "seabedImage", "seabedImages", "seabedRestore",
        "seabedRidge", "seabedSaveImage", "seabedSeed", "seabedUndo",
        -- Object constructors / class tables (REGISTER_SCRIPT_[SUB]CLASS[_NO_CREATE]).
        "Artifact", "Asteroid", "BeamEffect", "BlackHole", "CpuShip", "EMPMissile",
        "ElectricExplosionEffect", "ExplosionEffect", "FactionInfo", "HVLI", "HomingMissile",
        "Mine", "MissileWeapon", "ModelData", "Nebula", "Nuke", "Planet", "PlayerSpaceship",
        "ScanProbe", "ScienceDatabase", "Script", "ScriptStorage", "ShipTemplate",
        "ShipTemplateBasedObject", "SpaceObject", "SpaceShip", "SpaceStation", "SupplyDrop",
        "TutorialGame", "VisualAsteroid", "WarpJammer", "WormHole", "Zone",
    },
}

std = "ee_sandbox+ee_api"
max_line_length = 120
max_cyclomatic_complexity = 10

-- scripts/utils.lua helpers, available once a script does require("utils.lua").
read_globals = {"distance", "angleRotation", "angleHeading", "vectorFromAngle", "setCirclePos",
    "createObjectsOnLine", "mergeTables", "placeRandomAroundPoint", "placeRandomObjects", "formatTime"}

-- Comms scripts receive these as globals (commsScriptInterface.cpp:99-105).
files["**/comms_*.lua"] = {read_globals = {"comms_source", "comms_target"}}

-- Add each module's public functions here, e.g. the sonar module's exports:
files["**/sonar_system.lua"] = {globals = {"enableSonarSystem", "updateSonar"}}
files["**/creatures.lua"] = {globals = {"creatureFight", "creatureFlight", "creatureFreeze", "creatureGuard",
    "setCreaturesHunt", "spawnKraken", "updateCreatures", "addCreatureGMFunctions"}}
files["**/seabed_tools.lua"] = {globals = {"addSeabedGMFunctions"}}
-- Only scenarios define the engine entry points (scriptInterface.cpp:247-279 init, :483-506 update).
files["**/scenario_*.lua"] = {globals = {"init", "update"}, read_globals = {"enableSonarSystem", "updateSonar",
    "creatureFight", "creatureFlight", "creatureFreeze", "creatureGuard", "setCreaturesHunt", "spawnKraken",
    "updateCreatures", "addCreatureGMFunctions", "addSeabedGMFunctions"}}

-- Upstream files keep their own style: tools/check.sh skips luacheck for files git tracks upstream.
