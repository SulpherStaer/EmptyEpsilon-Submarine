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

- `utils.lua`
  - `perlin_noise.lua`

## Scenarios

- `scenario_10_empty.lua`: an empty map for a GM
- `scenario_90_submarine.lua`, `scenario_91_seabed_test.lua`: test maps
- `scenario_92_showboat.lua`: the sonar demo

The submarine build dropped upstream's other scenarios, the tutorials and their helper libraries; they are in git history (tag EE-2024.12.08).

## Scripts for scenarios

- `supply_drop.lua`
  - uses `comms_supply_drop.lua`

## Communication

The default communication scripts for each created ship or station.

- `comms_ship.lua` (hard-coded default for ships)
- `comms_station.lua` (hard-coded default for stations)
  - uses `supply_drop.lua`
- `comms_supply_drop.lua` (used by `supply_drop.lua`)

They can be replaced by `obj:setCommsScript(filename)` or `obj:setCommsFunction(callback)`.
