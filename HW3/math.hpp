#pragma once

#include <cmath>

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

inline Vec3 operator+(Vec3 a, Vec3 b) {
    return {
        a.x + b.x,
        a.y + b.y,
        a.z + b.z
    };
}

inline Vec3 operator-(Vec3 a, Vec3 b) {
    return {
        a.x - b.x,
        a.y - b.y,
        a.z - b.z
    };
}

inline Vec3 operator*(Vec3 a, float s) {
    return {
        a.x * s,
        a.y * s,
        a.z * s
    };
}

inline Vec3 operator/(Vec3 a, float s) {
    return a * (1.0f / s);
}

inline float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline Vec3 normalized(Vec3 a) {
    const float length = std::sqrt(dot(a, a));

    return length > 0.0f ? a / length : Vec3{};
}

struct Vec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
};

// Используем векторы-столбцы: результат = матрица * вектор.
// Перенос располагается в последнем столбце матрицы.
struct Mat4 {
    float m[4][4] = {};
};

inline Vec4 operator*(const Mat4& a, Vec4 p) {
    return {
        a.m[0][0] * p.x + a.m[0][1] * p.y
            + a.m[0][2] * p.z + a.m[0][3] * p.w,

        a.m[1][0] * p.x + a.m[1][1] * p.y
            + a.m[1][2] * p.z + a.m[1][3] * p.w,

        a.m[2][0] * p.x + a.m[2][1] * p.y
            + a.m[2][2] * p.z + a.m[2][3] * p.w,

        a.m[3][0] * p.x + a.m[3][1] * p.y
            + a.m[3][2] * p.z + a.m[3][3] * p.w
    };
}

inline Mat4 identity() {
    Mat4 a;

    for (int i = 0; i < 4; ++i) {
        a.m[i][i] = 1.0f;
    }

    return a;
}