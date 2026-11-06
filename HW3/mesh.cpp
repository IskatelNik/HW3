#include "mesh.hpp"

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

#define TINYOBJLOADER_IMPLEMENTATION
#include "libss/tiny_obj_loader.h"

std::vector<Triangle> loadObj(const std::string& path) {
    tinyobj::attrib_t attributes;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;

    std::string warning;
    std::string error;

    const std::size_t slash = path.find_last_of("/\\");

    const std::string materialDirectory =
        slash == std::string::npos
        ? ""
        : path.substr(0, slash + 1);

    if (!tinyobj::LoadObj(
        &attributes,
        &shapes,
        &materials,
        &warning,
        &error,
        path.c_str(),
        materialDirectory.c_str(),
        true
    )) {
        throw std::runtime_error(
            "Cannot load OBJ '" + path + "': " + error
        );
    }

    if (!warning.empty()) {
        std::cerr << "OBJ warning: " << warning << '\n';
    }

    std::vector<Triangle> triangles;

    for (const auto& shape : shapes) {
        std::size_t offset = 0;

        for (unsigned int vertexCount : shape.mesh.num_face_vertices) {
            if (vertexCount != 3 ||
                offset + 3 > shape.mesh.indices.size()) {
                throw std::runtime_error(
                    "OBJ has an invalid or non-triangular face"
                );
            }

            Triangle triangle;
            bool hasAllNormals = true;

            for (int corner = 0; corner < 3; ++corner) {
                const tinyobj::index_t index =
                    shape.mesh.indices[offset + corner];

                if (index.vertex_index < 0 ||
                    3 * static_cast<std::size_t>(index.vertex_index) + 2
                    >= attributes.vertices.size()) {
                    throw std::runtime_error(
                        "OBJ has an invalid position index"
                    );
                }

                const std::size_t p =
                    3 * static_cast<std::size_t>(index.vertex_index);

                triangle.vertices[corner].position = {
                    attributes.vertices[p],
                    attributes.vertices[p + 1],
                    attributes.vertices[p + 2]
                };

                if (index.normal_index < 0) {
                    hasAllNormals = false;
                }
                else {
                    const std::size_t n =
                        3 * static_cast<std::size_t>(index.normal_index);

                    if (n + 2 >= attributes.normals.size()) {
                        throw std::runtime_error(
                            "OBJ has an invalid normal index"
                        );
                    }

                    triangle.vertices[corner].normal = {
                        attributes.normals[n],
                        attributes.normals[n + 1],
                        attributes.normals[n + 2]
                    };
                }
            }

            if (!hasAllNormals) {
                const Vec3 a =
                    triangle.vertices[1].position
                    - triangle.vertices[0].position;

                const Vec3 b =
                    triangle.vertices[2].position
                    - triangle.vertices[0].position;

                const Vec3 faceNormal = normalized(cross(a, b));

                for (Vertex& vertex : triangle.vertices) {
                    vertex.normal = faceNormal;
                }
            }

            triangles.push_back(triangle);
            offset += 3;
        }
    }

    if (triangles.empty()) {
        throw std::runtime_error(
            "OBJ contains no triangular faces"
        );
    }

    return triangles;
}