#ifndef VECTOR3_H
#define VECTOR3_H

#include <cmath>
#include <iostream>


class vector3{
    public:
        // Variables
        float x;
        float y;
        float z;

        // Constructors
        vector3(): x(0), y(0), z(0) {};
        vector3(float x, float y, float z) : x(x), y(y), z(z) {};

        // Methods
        vector3 operator+(const vector3& v) const{
            return vector3(x + v.x, y + v.y, z + v.z);
        }
        vector3 operator-(const vector3& v) const{
            return vector3(x - v.x, y - v.y, z - v.z);
        }
        vector3 operator*(float scalar) const{
            return vector3(x * scalar, y * scalar, z * scalar);
        }
        float dotProduct(const vector3& v) const{
            return ((x * v.x) + (y * v.y) + (z * v.z));
        }
        vector3 vectorMultpilcation(const vector3 &v) const{
            return vector3(x * v.x, y * v.y, z * v.z);
        }
        vector3 crossProduct(const vector3& v) const{
            return vector3(
                (y * v.z) - (z * v.y),
                (z * v.x) - (x * v.z),
                (x * v.y) - (y * v.x)
            );
        }
        vector3 normalize() const{
            float magnitude = std::sqrt(x*x + y*y + z*z);
            return vector3(x / magnitude, y / magnitude, z / magnitude);
        }
        vector3 reflect(const vector3& normal) const {
            return *this - (normal * (2.0f * this->dotProduct(normal)));
        }


};

#endif