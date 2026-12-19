#include "scienceDatabase.h"
#include "shipTemplate.h"

#include "scriptInterface.h"


/// A ScienceDatabase entry stores information displayed to all players in the Science database tab or Database standalone screen.
/// Each ScienceDatabase entry can contain key/value pairs, an image, and a 3D ModelData.
///
/// A ScienceDatabase entry can also be the parent of many ScienceDatabases or the child of one ScienceDatabase, creating a hierarchical structure.
/// Each ScienceDatabase without a parent is a top-level entry in the player-viewed database interface.
/// Each child ScienceDatabase entry is displayed only when its parent entry is selected.
///
/// The entries are loaded from scripts/science_db.lua upon launching a scenario, which can add its own.
///
/// Each ScienceDatabase entry has a unique identifier regardless of its displayed order, and multiple entries can have the same name.
/// Changes to ScienceDatabases appear in the UI only after a player opens the Database or selects an entry.
///
/// To retrieve a 1-indexed table of all parentless entries, use the global function getScienceDatabases().
/// You can then use this class's functions to get child entries and entry data.
///
/// Example:
/// -- Creates a new parentless entry named "Species", with an entry containing a key/value
/// ScienceDatabase():setName("Species"):addEntry("Canines"):addKeyValue("Legs","4")
/// sdb = getScienceDatabases() -- returns a 1-indexed table of top-level entries
///
/// for i,db in pairs(sdb) do
///   if (db:getName() == "Species") then
///     entry = db -- assigns the ScienceDatabase with the name "Species"
///  end
/// end
///
/// species = entry:getEntries()[1] -- species = "Canines"
/// legs = species:getKeyValue("Legs") -- legs = "4"
REGISTER_SCRIPT_CLASS(ScienceDatabase)
{
    /// Sets this ScienceDatabase entry's displayed name.
    /// Example: entry:setName("Species")
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, setName);
    /// Returns this ScienceDatabase entry's displayed name.
    /// Example: entry:getName()
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getName);
    /// Returns this ScienceDatabase entry's unique multiplayer_id.
    /// Examples: entry:getId() -- returns the entry's ID
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getId);
    /// Return this ScienceDatabase entry's parent entry's unique multiplayer_id.
    /// Returns 0 if the entry has no parent.
    /// Example: entry:getParentId() -- returns the parent entry's ID
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getParentId);
    /// Creates a ScienceDatabase entry with the given name as a child of this ScienceDatabase entry.
    /// Returns the newly created entry. Chaining addEntry() creates a child of the new child entry.
    /// Examples:
    /// species:addEntry("Canines") -- adds an entry named "Canines" as a child of ScienceDatabase species
    /// -- Adds an entry named "Felines" as a child of species, and an entry named "Calico" as a child of "Felines"
    /// species:addEntry("Felines"):addEntry("Calico")
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, addEntry);
    /// Returns the first child ScienceDatabase entry of this ScienceDatabase entry found with the given case-insensitive name.
    /// Multiple entries can have the same name.
    /// Returns nil if no entry is found.
    /// Example: entry:getEntryByName("canines") -- returns the "Canines" entry in sdb
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getEntryByName);
    /// Returns a 1-indexed table of all child entries in this ScienceDatabase entry, in arbitrary order.
    /// To return parentless top-level ScienceDatabase entries, use the global function getScienceDatabases().
    /// Examples:
    /// entry = getScienceDatabases()[1] -- returns the first parentless entry
    /// entry:getEntries() -- returns all of its child entries
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getEntries);
    /// Returns true if this ScienceDatabase entry has child entries.
    /// Example: entry:hasEntries()
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, hasEntries);
    /// Adds a key/value pair to this ScienceDatabase entry's key/value data.
    /// The Database view's center column displays all key/value data when its entry is selected.
    /// Chaining addKeyValue() adds each key/value to the same entry.
    /// Warning: addKeyValue() can add entries with duplicate keys. To avoid this, use setKeyValue() instead.
    /// Example:
    /// -- Adds "Legs","4" and "Ears","2" to the entry's key/value data.
    /// entry:addKeyValue("Legs","4"):addKeyValue("Ears","2")
    /// entry:addKeyValue("Legs","2") -- adds "Legs","2", even if "Legs","4" is already present
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, addKeyValue);
    /// Sets the value of all key/value pairs matching the given case-insensitive key in this ScienceDatabase entry's key/value data.
    /// If the key already exists, this changes its value.
    /// If duplicate matching keys exist, this changes all of their values.
    /// If the key doesn't exist, this acts as addKeyValue().
    /// Examples:
    /// -- Assuming entry already has "Legs","4" as a key/value
    /// entry:setKeyValue("Legs","2") -- changes this entry's "Legs" value to "2"
    /// entry:setKeyValue("Arms","2") -- adds "Arms","2" to the entry's key/value data
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, setKeyValue);
    /// Returns the value of the first matching case-insensitive key found in this ScienceDatabase entry's key/value data.
    /// Returns an empty string if the key doesn't exist.
    /// Example: entry:getKeyValue("Legs") -- returns the value if found or "" if not
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getKeyValue);
    /// Returns a table containing all key/value pairs in this ScienceDatabase entry.
    /// Warning: Duplicate keys appear only once, with the last value found.
    /// Example:
    /// entry:getKeyValues() -- returns the key/value table for this entry
    /// for k,v in pairs(kv) do print(k,v) end -- Print each key/value pair for this entry to the console
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getKeyValues);
    /// Removes all key/value pairs matching the given case-insensitive key in this ScienceDatabase entry's key/value data.
    /// If duplicate matching keys exist, this removes all of them.
    /// Example: entry:removeKey("Legs") -- removes all key/value data with the key "Legs"
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, removeKey);
    /// Sets this ScienceDatabase entry's longform description to the given string.
    /// The Database view's right column displays the longform description when its entry is selected.
    /// Example: entry:setLongDescription("This species is known for its loyalty...")
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, setLongDescription);
    /// Returns this ScienceDatabase entry's longform description.
    /// Returns an empty string if no description is set.
    /// Example: entry:getLongDescription()
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getLongDescription);
    /// Sets this ScienceDatabase entry's image file to the given filename.
    /// Valid values are filenames to PNG files relative to the resources/ directory.
    /// An empty string removes any set image.
    /// Example: entry:setImage("retriever.png") -- sets the entry's image to the file "resources/retriever.png"
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, setImage);
    /// Returns this ScienceDatabase entry's image filename.
    /// Returns an empty string if no image is set.
    /// Example: entry:getImage()
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, getImage);
    /// Sets the 3D appearance, by ModelData name, used for this ScienceDatabase entry.
    /// ModelData objects define a 3D mesh, textures, adjustments, and collision box, and are loaded from scripts/model_data.lua when EmptyEpsilon is launched.
    /// Example: entry:setModelDataName("AtlasHeavyFighterYellow") -- uses the ModelData named "AtlasHeavyFighterYellow"
    REGISTER_SCRIPT_CLASS_FUNCTION(ScienceDatabase, setModelDataName);
}

PVector<ScienceDatabase> ScienceDatabase::science_databases;

REGISTER_MULTIPLAYER_CLASS(ScienceDatabase, "ScienceDatabase");
ScienceDatabase::ScienceDatabase()
: MultiplayerObject("ScienceDatabase")
{
    registerMemberReplication(&parent_id);
    registerMemberReplication(&name);
    registerMemberReplication(&model_data_name);
    registerMemberReplication(&long_description);
    registerMemberReplication(&image);
    registerMemberReplication(&keyValuePairs);

    science_databases.push_back(this);
    name = "???";
}

void ScienceDatabase::destroy()
{
    // if this code is used in the client, the server could try to destroy an object that has already been destroyed
    if(this->isDestroyed()) return;

    auto my_id = this->getId();
    MultiplayerObject::destroy();
    ScienceDatabase::science_databases.remove(this);

    while (true)
    {
        // we don't save a iterator between each loop as when we call ScienceDatabase::destroy our iterator may be invalidated
        auto it=find_if(ScienceDatabase::science_databases.begin(),ScienceDatabase::science_databases.end(),[my_id](P<ScienceDatabase> db){return !db->isDestroyed() && db->getParentId() == my_id;});
        if (it == ScienceDatabase::science_databases.end())
        {
            break;
        }
        (*it)->destroy();
    }
}

P<ScienceDatabase> ScienceDatabase::addEntry(string name)
{
    P<ScienceDatabase> e = new ScienceDatabase();
    e->parent_id = this->getId();
    e->setName(name);
    return e;
}

void ScienceDatabase::addKeyValue(string key, string value)
{
    keyValuePairs.push_back(KeyValue(key, value));
}

string ScienceDatabase::getKeyValue(string key)
{
    auto normalized_key = normalizeName(key);

    for (auto kv : keyValuePairs)
    {
        if (kv.getNormalizedKey() == normalized_key)
        {
            return kv.getValue();
        }
    }
    return "";
}

void ScienceDatabase::setKeyValue(string key, string value)
{
    bool is_set = false;
    auto normalized_key = normalizeName(key);

    for (auto& kv : keyValuePairs)
    {
        if (kv.getNormalizedKey() == normalized_key)
        {
            kv.setValue(value);
            is_set = true;
        }
    }
    if (!is_set) { addKeyValue(key, value); }
}

void ScienceDatabase::removeKey(string key)
{
    auto normalized_key = normalizeName(key);
    keyValuePairs.erase(std::remove_if(keyValuePairs.begin(), keyValuePairs.end(), [normalized_key](KeyValue& kv) { return kv.getNormalizedKey() == normalized_key; }), keyValuePairs.end());
}

std::map<string, string> ScienceDatabase::getKeyValues()
{
    std::map<string, string> map;
    for (auto kv : keyValuePairs)
    {
        map.insert(std::make_pair(kv.getKey(), kv.getValue()));
    }

    return map;
}

void ScienceDatabase::setLongDescription(string text)
{
    long_description = text;
}


void ScienceDatabase::setModelData(P<ModelData> model_data)
{
    this->model_data_name = model_data->getName();
}

void ScienceDatabase::setModelDataName(string model_data_name)
{
    this->model_data_name = model_data_name;
}

bool ScienceDatabase::hasModelData()
{
    return model_data_name != "";
}

P<ModelData> ScienceDatabase::getModelData()
{
    if (hasModelData())
    {
        return ModelData::getModel(model_data_name);
    }
    else
    {
        return nullptr;
    }
}

P<ScienceDatabase> ScienceDatabase::getEntryByName(string name)
{
    return queryScienceDatabase(name, this->getId());
}

P<ScienceDatabase> ScienceDatabase::getEntryById(int32_t id)
{
    P<ScienceDatabase> entry;

    for(auto sd : ScienceDatabase::science_databases)
    {
        if (sd->getId() == id)
        {
            entry = sd;
        }
    }

    return entry;
}

bool ScienceDatabase::hasEntries()
{
    for(auto sd : ScienceDatabase::science_databases)
    {
        if (sd->getParentId() == this->getId())
        {
            return true;
        }
    }

    return false;
}

PVector<ScienceDatabase> ScienceDatabase::getEntries()
{
    PVector<ScienceDatabase> entries;
    for(auto sd : ScienceDatabase::science_databases)
    {
        if (sd->getParentId() == this->getId())
        {
            entries.push_back(sd);
        }
    }

    return entries;
}

P<ScienceDatabase> ScienceDatabase::queryScienceDatabase(string name, int32_t parent_id = 0)
{
    name = normalizeName(name);

    for(auto sd : ScienceDatabase::science_databases)
    {
        if (sd->getParentId() == parent_id && sd->getNormalizedName() == name)
        {
            return sd;
        }
    }

    return nullptr;
}

static int queryScienceDatabaseById(lua_State* L)
{
    P<ScienceDatabase> entry = nullptr;
    entry = ScienceDatabase::getEntryById(luaL_checknumber(L, 1));

    if (!entry)
    {
        // No entry with this multiplayer_id.
        return 0;
    }

    return convert<P<ScienceDatabase> >::returnType(L, entry);
}

/// P<ScienceDatabase> queryScienceDatabaseById(int id)
/// Returns the ScienceDatabase entry with the given unique multiplayer_id.
/// Returns nil if no entry is found.
/// Example: queryScienceDatabaseById(4) -- returns the entry with ID 4
REGISTER_SCRIPT_FUNCTION(queryScienceDatabaseById);

static int queryScienceDatabase(lua_State* L)
{
    P<ScienceDatabase> entry = nullptr;

    for(int i=1; i<=lua_gettop(L); i++)
    {
        string segment = string(luaL_checkstring(L, i));
        entry = ScienceDatabase::queryScienceDatabase(segment, entry ? entry->getId() : 0);

        if (!entry)
        {
            // no entry at that path
            return 0;
        }
    }

    return convert<P<ScienceDatabase> >::returnType(L, entry);
}

/// P<ScienceDatabase> queryScienceDatabase(std::vector<string> path)
/// Returns the first ScienceDatabase entry with a matching case-insensitive name within the ScienceDatabase hierarchy.
/// You must provide the full path to the entry by using multiple arguments, starting with the top-level entry.
/// Returns nil if no entry is found.
/// Example: queryScienceDatabase("natural", "mine") -- returns the entry named "Mine" with the parent named "Natural"
REGISTER_SCRIPT_FUNCTION(queryScienceDatabase);

static int getScienceDatabases(lua_State* L)
{
    PVector<ScienceDatabase> entries;
    for(auto sd : ScienceDatabase::science_databases)
    {
        if (sd->getParentId() == 0)
        {
            entries.push_back(sd);
        }
    }

    return convert<PVector<ScienceDatabase>>::returnType(L, entries);;
}

/// PVector<ScienceDatabase> getScienceDatabases()
/// Returns a 1-indexed table of all ScienceDatabase entries that don't have a parent entry.
/// Use ScienceDatabase:getEntries() or ScienceDatabase:getEntryByName() to inspect the result.
/// See also queryScienceDatabase().
/// Example:
/// sdbs = getScienceDatabases() -- returns all top-level science databases
/// entry = sdbs[1] -- returns the first top-level entry
REGISTER_SCRIPT_FUNCTION(getScienceDatabases);

void flushDatabaseData()
{
    while(!ScienceDatabase::science_databases.empty()) {
        if (!ScienceDatabase::science_databases.back()->isDestroyed())
        {
            ScienceDatabase::science_databases.back()->destroy();
        }
        else
        {
            ScienceDatabase::science_databases.pop_back();
        }
    }
}
