#pragma once

#include <algorithm>
#include <cmath>

#include "math.hpp"

class Camera {
public:
    Vec3 position = { 4.6f, 1.9f, 4.1f };
    Vec3 target = { 0.0f, 0.0f, 0.0f };
    Vec3 up = { 0.0f, 1.0f, 0.0f };

    float fovYDegrees = 50.0f;
    float aspect = 1.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    void frameBounds(Vec3 minimum, Vec3 maximum) {
        target = (minimum + maximum) * 0.5f;

        const Vec3 diagonal = maximum - minimum;

        float radius =
            std::sqrt(dot(diagonal, diagonal)) * 0.5f;

        radius = std::max(radius, 0.001f);

        const float halfFov =
            fovYDegrees * 3.141f / 360.0f;

        const float distance =
            1.05f * radius / std::sin(halfFov);

        position =
            target
            + normalized(Vec3{ -1.0f, 0.35f, 0.7f }) * distance;

        nearPlane =
            std::max(0.01f, distance - 2.0f * radius);

        farPlane = distance + 2.0f * radius;
    }

    Mat4 viewMatrix() const {
        const Vec3 forward = normalized(target - position);
        const Vec3 right = normalized(cross(forward, up));
        const Vec3 realUp = cross(right, forward);

        Mat4 view = identity();

        view.m[0][0] = right.x;
        view.m[0][1] = right.y;
        view.m[0][2] = right.z;

        view.m[1][0] = realUp.x;
        view.m[1][1] = realUp.y;
        view.m[1][2] = realUp.z;

        view.m[2][0] = -forward.x;
        view.m[2][1] = -forward.y;
        view.m[2][2] = -forward.z;

        view.m[0][3] = -dot(right, position);
        view.m[1][3] = -dot(realUp, position);
        view.m[2][3] = dot(forward, position);

        return view;
    }

    Mat4 projectionMatrix() const {
        const float radians =
            fovYDegrees * 3.141f / 180.0f;

        const float scale =
            1.0f / std::tan(radians * 0.5f);

        Mat4 projection;

        projection.m[0][0] = scale / aspect;
        projection.m[1][1] = scale;

        projection.m[2][2] =
            -(farPlane + nearPlane) / (farPlane - nearPlane);

        projection.m[2][3] =
            -2.0f * farPlane * nearPlane
            / (farPlane - nearPlane);

        projection.m[3][2] = -1.0f;

        return projection;
    }
};