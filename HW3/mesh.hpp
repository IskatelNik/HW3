#pragma once

#include <string>
#include <vector>

#include "math.hpp"

struct Vertex {
    Vec3 position;
    Vec3 normal;
};

struct Triangle {
    Vertex vertices[3];
};

std::vector<Triangle> loadObj(const std::string& path);