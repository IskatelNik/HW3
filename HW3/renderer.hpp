#pragma once

#include <cstddef>
#include <vector>

#include "camera.hpp"
#include "mesh.hpp"

struct VertexOutput {
    Vec4 clip; //Итоговое положение
    Vec3 worldPosition;
    Vec3 worldNormal;
};

VertexOutput vertexShader(
    const Vertex& vertex,
    const Mat4& model, 
    const Mat4& view,
    const Mat4& projection
);

Vec3 fragmentShader(
    Vec3 worldPosition,
    Vec3 worldNormal,
    Vec3 cameraPosition,
    Vec3 lightDirection
);

class Renderer {
public:
    Renderer(int width, int height);

    std::size_t draw(
        const std::vector<Triangle>& triangles,
        const Camera& camera,
        Vec3 lightDirection
    );

    int width() const {
        return width_;
    }

    int height() const {
        return height_;
    }

    const std::vector<unsigned char>& pixels() const {
        return pixels_;
    }

private:
    int width_;
    int height_;

    std::vector<unsigned char> pixels_;
    std::vector<float> depth_;
};