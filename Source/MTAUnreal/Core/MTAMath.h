// Small dependency-free math helpers shared by the simulation core.
// The core uses SI units (metres, seconds, kilograms) and needs no engine headers,
// so every rule in it can be compiled and tested with a plain C++ compiler.
#pragma once

#include <algorithm>
#include <cmath>

namespace mta
{
constexpr double Pi = 3.14159265358979323846;

struct Vec3
{
    double X = 0.0;
    double Y = 0.0;
    double Z = 0.0;

    constexpr Vec3() = default;
    constexpr Vec3(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}

    Vec3 operator+(const Vec3& Other) const { return Vec3(X + Other.X, Y + Other.Y, Z + Other.Z); }
    Vec3 operator-(const Vec3& Other) const { return Vec3(X - Other.X, Y - Other.Y, Z - Other.Z); }
    Vec3 operator-() const { return Vec3(-X, -Y, -Z); }
    Vec3 operator*(double S) const { return Vec3(X * S, Y * S, Z * S); }
    Vec3 operator/(double S) const { return Vec3(X / S, Y / S, Z / S); }

    Vec3& operator+=(const Vec3& Other) { X += Other.X; Y += Other.Y; Z += Other.Z; return *this; }
    Vec3& operator-=(const Vec3& Other) { X -= Other.X; Y -= Other.Y; Z -= Other.Z; return *this; }
    Vec3& operator*=(double S) { X *= S; Y *= S; Z *= S; return *this; }
};

inline Vec3 operator*(double S, const Vec3& V) { return V * S; }

inline double Clamp(double V, double Lo, double Hi)
{
    return V < Lo ? Lo : (V > Hi ? Hi : V);
}

inline double Lerp(double A, double B, double T)
{
    return A + (B - A) * T;
}

inline double SmoothStep(double Edge0, double Edge1, double X)
{
    const double T = Clamp((X - Edge0) / (Edge1 - Edge0), 0.0, 1.0);
    return T * T * (3.0 - 2.0 * T);
}

inline double Dot(const Vec3& A, const Vec3& B)
{
    return A.X * B.X + A.Y * B.Y + A.Z * B.Z;
}

inline Vec3 Cross(const Vec3& A, const Vec3& B)
{
    return Vec3(
        A.Y * B.Z - A.Z * B.Y,
        A.Z * B.X - A.X * B.Z,
        A.X * B.Y - A.Y * B.X);
}

inline double LengthSq(const Vec3& V)
{
    return Dot(V, V);
}

inline double Length(const Vec3& V)
{
    return std::sqrt(LengthSq(V));
}

inline double Distance(const Vec3& A, const Vec3& B)
{
    return Length(A - B);
}

inline Vec3 Normalize(const Vec3& V, const Vec3& Fallback = Vec3(0.0, 0.0, 1.0))
{
    const double Len = Length(V);
    if (Len < 1e-12)
    {
        return Fallback;
    }
    return V / Len;
}

inline double AngleBetween(const Vec3& A, const Vec3& B)
{
    return std::acos(Clamp(Dot(Normalize(A), Normalize(B)), -1.0, 1.0));
}
}
