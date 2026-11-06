#include "renderer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

VertexOutput vertexShader(
    const Vertex& vertex,
    const Mat4& model,
    const Mat4& view,
    const Mat4& projection
) {
    const Vec4 world = model * Vec4{
        vertex.position.x,
        vertex.position.y,
        vertex.position.z,
        1.0f
    };

    const Vec4 clip = projection * (view * world);

    return {
        clip,
        {world.x, world.y, world.z},
        normalized(vertex.normal)
    };
}

Vec3 fragmentShader(
    Vec3 worldPosition,
    Vec3 worldNormal,
    Vec3 cameraPosition,
    Vec3 lightDirection
) {
    Vec3 n = normalized(worldNormal);
    const Vec3 l = normalized(lightDirection);
    const Vec3 v = normalized(cameraPosition - worldPosition);

    // Для тонких поверхностей используем двустороннее освещение.
    if (dot(n, v) < 0.0f) {
        n = n * -1.0f;
    }

    const float diffuse = std::max(0.0f, dot(n, l));

    const Vec3 reflected =
        n * (2.0f * dot(n, l)) - l;

    const float specular = diffuse > 0.0f
        ? std::pow(
            std::max(0.0f, dot(v, reflected)),
            32.0f
        )
        : 0.0f;

    const Vec3 ambientColor{ 0.035f, 0.070f, 0.105f };
    const Vec3 diffuseColor{ 0.24f, 0.57f, 0.87f };
    const Vec3 specularColor{ 0.85f, 0.88f, 0.92f };

    return ambientColor
        + diffuseColor * diffuse
        + specularColor * specular;
}

namespace {

    struct ScreenVertex {
        float x;
        float y;
        float z;
        float inverseW;

        Vec3 position;
        Vec3 normal;
    };

    float edge(
        const ScreenVertex& a,
        const ScreenVertex& b,
        float x,
        float y
    ) {
        return (x - a.x) * (b.y - a.y)
            - (y - a.y) * (b.x - a.x);
    }

    unsigned char toByte(float value) {
        return static_cast<unsigned char>(
            std::round(
                std::clamp(value, 0.0f, 1.0f) * 255.0f
            )
            );
    }

} 

Renderer::Renderer(int width, int height)
    : width_(width),
    height_(height),
    pixels_(width* height * 3),
    depth_(
        width* height,
        std::numeric_limits<float>::infinity()
    )
{
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int index = (y * width + x) * 3;

            pixels_[index] = 24;
            pixels_[index + 1] = 34;
            pixels_[index + 2] = 54;
        }
    }
}

std::size_t Renderer::draw(
    const std::vector<Triangle>& triangles,
    const Camera& camera,
    Vec3 lightDirection
) {
    const Mat4 model = identity();
    const Mat4 view = camera.viewMatrix();
    const Mat4 projection = camera.projectionMatrix();

    std::size_t visibleFragments = 0;

    for (const Triangle& triangle : triangles) {
        ScreenVertex screen[3];
        bool valid = true;

        for (int i = 0; i < 3; ++i) {
            const VertexOutput out = vertexShader(
                triangle.vertices[i],
                model,
                view,
                projection
            );

            if (!(out.clip.w > 0.0f)
                || !std::isfinite(out.clip.w)) {
                valid = false;
                break;
            }

            const float invW = 1.0f / out.clip.w;

            const float ndcX = out.clip.x * invW;
            const float ndcY = out.clip.y * invW;
            const float ndcZ = out.clip.z * invW;

            if (!std::isfinite(ndcX)
                || !std::isfinite(ndcY)
                || !std::isfinite(ndcZ)) {
                valid = false;
                break;
            }

            screen[i] = {
                (ndcX * 0.5f + 0.5f) * width_,

                (1.0f - (ndcY * 0.5f + 0.5f)) * height_,

                ndcZ,
                invW,
                out.worldPosition,
                out.worldNormal
            };
        }

        if (!valid) {
            continue;
        }

        const float area = edge(
            screen[1],
            screen[2],
            screen[0].x,
            screen[0].y
        );

        if (std::abs(area) < 1e-8f) {
            continue;
        }

        const int minX = std::max(
            0,
            static_cast<int>(
                std::floor(
                    std::min({
                        screen[0].x,
                        screen[1].x,
                        screen[2].x
                        })
                )
                )
        );

        const int maxX = std::min(
            width_ - 1,
            static_cast<int>(
                std::ceil(
                    std::max({
                        screen[0].x,
                        screen[1].x,
                        screen[2].x
                        })
                )
                )
        );

        const int minY = std::max(
            0,
            static_cast<int>(
                std::floor(
                    std::min({
                        screen[0].y,
                        screen[1].y,
                        screen[2].y
                        })
                )
                )
        );

        const int maxY = std::min(
            height_ - 1,
            static_cast<int>(
                std::ceil(
                    std::max({
                        screen[0].y,
                        screen[1].y,
                        screen[2].y
                        })
                )
                )
        );

        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                const float px = x + 0.5f;
                const float py = y + 0.5f;

                const float b0 =
                    edge(screen[1], screen[2], px, py) / area;

                const float b1 =
                    edge(screen[2], screen[0], px, py) / area;

                const float b2 = 1.0f - b0 - b1;

                if (b0 < -1e-6f
                    || b1 < -1e-6f
                    || b2 < -1e-6f) {
                    continue;
                }

                const float z =
                    b0 * screen[0].z
                    + b1 * screen[1].z
                    + b2 * screen[2].z;

                if (z < -1.0f || z > 1.0f) {
                    continue;
                }

                const int pixelIndex = y * width_ + x;

                if (z >= depth_[pixelIndex]) {
                    continue;
                }

                const float q0 = b0 * screen[0].inverseW;
                const float q1 = b1 * screen[1].inverseW;
                const float q2 = b2 * screen[2].inverseW;

                const float sum = q0 + q1 + q2;

                if (sum <= 0.0f) {
                    continue;
                }

                const float p0 = q0 / sum;
                const float p1 = q1 / sum;
                const float p2 = q2 / sum;

                const Vec3 position =
                    screen[0].position * p0
                    + screen[1].position * p1
                    + screen[2].position * p2;

                const Vec3 normal =
                    screen[0].normal * p0
                    + screen[1].normal * p1
                    + screen[2].normal * p2;

                const Vec3 color = fragmentShader(
                    position,
                    normal,
                    camera.position,
                    lightDirection
                );

                depth_[pixelIndex] = z;

                pixels_[3 * pixelIndex] = toByte(color.x);
                pixels_[3 * pixelIndex + 1] = toByte(color.y);
                pixels_[3 * pixelIndex + 2] = toByte(color.z);

                ++visibleFragments;
            }
        }
    }

    return visibleFragments;
}