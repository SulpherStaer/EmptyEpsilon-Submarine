# The directory `scripts`

The Lua files are used in different ways.

## Hard-coded usage

These files should be equal on the server and all clients.

- `factionInfo.lua`
- `model_data.lua`
- `science_db.lua`
- `shipTemplates_*.lua`

The following files only need to exist on the server.

## Useful to `require` in scenarios

- `seabed_tools.lua`: empty, for scenario files that call `addSeabedGMFunctions()`; the tools are behind "Edit map" on the GM screen
- `utils.lua`
  - `perlin_noise.lua`

## Scenarios

- `scenario_90_submarine.lua`: a random ocean with every creature and an enemy sub

The submarine build dropped upstream's scenarios, the tutorials and their helper libraries; they are in git history (tag EE-2024.12.08).

## Communication

- `comms_ship.lua`: hard-coded default comms script for ships.

The submarine build has no stations, so upstream's `comms_station.lua` and the supply drop scripts are gone.

They can be replaced by `obj:setCommsScript(filename)` or `obj:setCommsFunction(callback)`.
