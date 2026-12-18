#ifndef GAME_GLOBAL_INFO_H
#define GAME_GLOBAL_INFO_H

#include "spaceObjects/playerSpaceship.h"
#include "script.h"
#include "GMScriptCallback.h"
#include "GMMessage.h"
#include "gameStateLogger.h"

class GameStateLogger;
class GameGlobalInfo;
extern P<GameGlobalInfo> gameGlobalInfo;

enum EPlayerWarpJumpDrive
{
    PWJ_ShipDefault = 0,
    PWJ_WarpDrive,
    PWJ_JumpDrive,
    PWJ_WarpAndJumpDrive,
    PWJ_None,
    PWJ_MAX,
};
enum EScanningComplexity
{
    SC_None = 0,
    SC_Simple,
    SC_Normal,
    SC_Advanced,
};
enum EHackingGames
{
    HG_Mine,
    HG_Lights,
    HG_All
};

class GameGlobalInfo : public MultiplayerObject, public Updatable
{
    P<GameStateLogger> state_logger;
    class SeabedStep
    {
    public:
        int number;
        int32_t seed;
        std::vector<float> features;
        std::vector<uint32_t> image;
        size_t connections;
        string image_name;
    };
    std::vector<SeabedStep> seabed_steps;
    int seabed_step_number = 0;
    float next_rock_check = 0.0f;
    void moveShipsOutOfRock();
public:
    /*!
     * \brief Maximum number of player ships.
     */
    static const int max_player_ships = 32;
private:
    int victory_faction;
    int32_t playerShipId[max_player_ships];
    int callsign_counter;
    /*!
     * \brief List of known scripts
     */
    PVector<Script> script_list;
public:
    string global_message;
    float global_message_timeout;

    string banner_string;

    std::vector<float> reputation_points;
    // Seabed definition (see seabed.h). Clients build the heightmap from these themselves.
    int32_t seabed_seed;
    std::vector<float> seabed_features;
    std::vector<uint32_t> seabed_image;     // the picture seabed_seed stands for, if any (seabedPackImage)
    // Server only. How many of seabed_features' floats, at the front, are the generated seabed's own connecting channels:
    // the seed brings them back, so clearing, undoing and exporting leave them alone.
    size_t seabed_connections = 0;
    string seabed_image_name;               // server only
    bool gm_dragging = false;               // server only: the GM is dragging objects, which may cross rock on the way
    bool isSeabedWall(glm::vec2 position);     // rock at the sub's depth; boulders don't count
    // All of these are for the server only.
    void setSeabedSeed(int32_t seed);
    // Pictures live in the seabeds folder of any resources folder. Loading returns false if the file can't be read.
    static std::vector<string> findSeabedImages();
    bool loadSeabedImage(string name, float width);
    string saveSeabedImage();               // returns where the new picture is, or "" if it can't be written
    // Undo: checkpoint before a change, restore to take back the last one. Both return the step's number; restore
    // returns 0 when there is nothing left to undo.
    int checkpointSeabed();
    int restoreSeabed();
    string getSeabedExport();               // Lua lines that build this seabed again
    EScanningComplexity scanning_complexity;
    //Hacking difficulty ranges from 0 to 3
    int hacking_difficulty;
    EHackingGames hacking_games;
    bool use_beam_shield_frequencies;
    bool use_system_damage;
    bool allow_main_screen_tactical_radar;
    bool allow_main_screen_long_range_radar;
    string gm_control_code;
    float elapsed_time;
    string scenario;
    std::unordered_map<string, string> scenario_settings;

    //List of script functions that can be called from the GM interface (Server only!)
    std::list<GMScriptCallback> gm_callback_functions;
    std::list<GMMessage> gm_messages;
    //When active, all comms request goto the GM as chat, and normal scripted converstations are disabled. This does not disallow player<->player ship comms.
    bool intercept_all_comms_to_gm;

    //Callback called when a new player ship is created on the ship selection screen.
    ScriptSimpleCallback on_new_player_ship;
    bool allow_new_player_ships = true;

    std::function<void(glm::vec2)> on_gm_click;

    GameGlobalInfo();
    virtual ~GameGlobalInfo();

    P<PlayerSpaceship> getPlayerShip(int index);
    void setPlayerShip(int index, P<PlayerSpaceship> ship);

    int findPlayerShip(P<PlayerSpaceship> ship);
    int insertPlayerShip(P<PlayerSpaceship> ship);
    /*!
     * \brief Set a faction to victorious.
     * \param string Name of the faction that won.
     */
    void setVictory(string faction_name) { victory_faction = FactionInfo::findFactionId(faction_name); }
    /*!
     * \brief Get ID of faction that won.
     * \param int
     */
    int getVictoryFactionId() { return victory_faction; }

    void addScript(P<Script> script);
    //Reset the global game state (called when we want to load a new scenario, and clear out this one)
    void reset();
    void setScenarioSettings(const string filename, std::unordered_map<string, string> new_settings);
    void startScenario(string filename, std::unordered_map<string, string> new_settings = {});

    virtual void update(float delta) override;
    virtual void destroy() override;
    string getMissionTime();

    string getNextShipCallsign();
};

string getSectorName(glm::vec2 position);
glm::vec2 sectorToXY(string sectorName);

REGISTER_MULTIPLAYER_ENUM(EScanningComplexity);
REGISTER_MULTIPLAYER_ENUM(EHackingGames);

template<> int convert<EScanningComplexity>::returnType(lua_State* L, EScanningComplexity complexity);
template<> int convert<EHackingGames>::returnType(lua_State* L, EHackingGames games);

#endif//GAME_GLOBAL_INFO_H
