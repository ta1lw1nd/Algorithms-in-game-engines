#pragma once
#include <cmath>
#include <raylib.h>
#include "physics_types.h"

// Невеликий набір вільних функцій, щоб фізика не залежала від операторів raymath.
namespace Engine::pm {

    inline Vector3 Add(Vector3 a, Vector3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
    inline Vector3 Sub(Vector3 a, Vector3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
    inline Vector3 Mul(Vector3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
    inline float Dot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    inline Vector3 Cross(Vector3 a, Vector3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
    inline float LengthSqr(Vector3 a) { return Dot(a, a); }
    inline float Length(Vector3 a) { return sqrtf(Dot(a, a)); }
    inline Vector3 Normalize(Vector3 a) {
        float l = Length(a);
        return l > 1e-12f ? Mul(a, 1.0f / l) : Vector3{ 0, 0, 0 };
    }
    inline Vector3 Neg(Vector3 a) { return { -a.x, -a.y, -a.z }; }
    inline float At(Vector3 a, int i) { return i == 0 ? a.x : (i == 1 ? a.y : a.z); }

    inline Quaternion QMul(Quaternion a, Quaternion b) {
        return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                 a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                 a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                 a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
    }
    inline Quaternion QNormalize(Quaternion q) {
        float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (l < 1e-12f) return { 0, 0, 0, 1 };
        return { q.x / l, q.y / l, q.z / l, q.w / l };
    }

    inline Mat3 MatFromQuat(Quaternion q) {
        float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
        float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
        float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
        Mat3 r;
        r.m[0] = 1 - 2 * (yy + zz); r.m[1] = 2 * (xy - wz);     r.m[2] = 2 * (xz + wy);
        r.m[3] = 2 * (xy + wz);     r.m[4] = 1 - 2 * (xx + zz); r.m[5] = 2 * (yz - wx);
        r.m[6] = 2 * (xz - wy);     r.m[7] = 2 * (yz + wx);     r.m[8] = 1 - 2 * (xx + yy);
        return r;
    }
    inline Vector3 MulVec(const Mat3& a, Vector3 v) {
        return { a.m[0] * v.x + a.m[1] * v.y + a.m[2] * v.z,
                 a.m[3] * v.x + a.m[4] * v.y + a.m[5] * v.z,
                 a.m[6] * v.x + a.m[7] * v.y + a.m[8] * v.z };
    }
    inline Vector3 MulVecT(const Mat3& a, Vector3 v) {      // a^T * v
        return { a.m[0] * v.x + a.m[3] * v.y + a.m[6] * v.z,
                 a.m[1] * v.x + a.m[4] * v.y + a.m[7] * v.z,
                 a.m[2] * v.x + a.m[5] * v.y + a.m[8] * v.z };
    }
    inline Vector3 Axis(const Mat3& a, int col) { return { a.m[col], a.m[3 + col], a.m[6 + col] }; }

    // I_world^-1 = R * diag(invI) * R^T
    inline Mat3 WorldInvInertia(const Mat3& R, Vector3 invI) {
        Mat3 out;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                out.m[i * 3 + j] = R.m[i * 3 + 0] * invI.x * R.m[j * 3 + 0]
                                 + R.m[i * 3 + 1] * invI.y * R.m[j * 3 + 1]
                                 + R.m[i * 3 + 2] * invI.z * R.m[j * 3 + 2];
        return out;
    }

    inline Vector3 PointVelocity(const RigidBody& b, Vector3 r) {
        return Add(b.linearVelocity, Cross(b.angularVelocity, r));
    }

}
