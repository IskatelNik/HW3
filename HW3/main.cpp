#define _CRT_SECURE_NO_WARNINGS

#include <algorithm>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <vector>

#include "mesh.hpp"
#include "renderer.hpp"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "libss/stb_image_write.h"

int main() {
    const int width = 800;
    const int height = 800;

    try {
        const std::vector<Triangle> triangles =
            loadObj("assets/low-poly-mill.obj");

        const float infinity =
            std::numeric_limits<float>::infinity();

        Vec3 minimum{ infinity, infinity, infinity };
        Vec3 maximum{ -infinity, -infinity, -infinity };

        for (const Triangle& triangle : triangles) {
            for (const Vertex& vertex : triangle.vertices) {
                const Vec3 p = vertex.position;

                minimum.x = std::min(minimum.x, p.x);
                minimum.y = std::min(minimum.y, p.y);
                minimum.z = std::min(minimum.z, p.z);

                maximum.x = std::max(maximum.x, p.x);
                maximum.y = std::max(maximum.y, p.y);
                maximum.z = std::max(maximum.z, p.z);
            }
        }

        Camera camera;

        camera.aspect =
            static_cast<float>(width)
            / static_cast<float>(height);

        camera.frameBounds(minimum, maximum);

        Renderer renderer(width, height);

        const Vec3 lightDirection =
            normalized(Vec3{ -0.8f, 0.75f, 0.7f });

        const std::size_t fragments =
            renderer.draw(triangles, camera, lightDirection);

        if (stbi_write_png(
            "output1.png",
            renderer.width(),
            renderer.height(),
            3,
            renderer.pixels().data(),
            renderer.width() * 3
        ) == 0) {
            std::cerr << "Cannot save output.png\n";
            return 1;
        }

        std::cout
            << "Loaded " << triangles.size() << " triangles\n"
            << "Accepted " << fragments << " fragments\n"
            << "Saved output.png\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}