#ifndef SEABED_H
#define SEABED_H

#include <glm/vec2.hpp>
#include <cstdint>
#include <vector>

// Seabed terrain shared by server and clients. Every machine builds the same heightmap from a replicated
// seed and feature list, so no map data is sent. Height 0 is the deepest floor, 1 the shallowest rock.
// Integer hashing and plain float arithmetic only, so GCC and MSVC builds agree.

// Feature list layout, flat so it replicates as one vector: kind, width, point count, then x,y per point.
static constexpr float seabed_channel = 0.0f;
static constexpr float seabed_ridge = 1.0f;
static constexpr float seabed_cell_size = 500.0f;   // world units between cached height samples

void seabedAddFeature(std::vector<float>& features, float kind, float width, const std::vector<glm::vec2>& points);
float seabedHeight(int32_t seed, const std::vector<float>& features, glm::vec2 position);
// Height at the centre of a grid cell, cached until the seed or the features change.
float seabedCellHeight(int32_t seed, const std::vector<float>& features, glm::ivec2 cell);

#endif//SEABED_H
