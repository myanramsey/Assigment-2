#ifndef OBJECT_H
#define OBJECT_H

#include "vector3.h"
#include "ray.h"

class Object {
public:
    // Material Properties
    vector3 color;
    vector3 ambientK, diffuseK, specularK; // Ambient, Diffuse, Specular coefficients
    float shininess;

    // Glazing Properties
    bool isGlazed;
    float reflectivity; // 0.0 (non-reflective) to 1

    Object() : color(1,1,1), ambientK(0.1,0.1,0.1), diffuseK(0.8,0.8,0.8), specularK(1,1,1), shininess(50) {}

    // Pure Virtual Function: Children MUST implement this!
    virtual bool intersect(const ray& r, float& t_closest, vector3& n) const = 0;

    ~Object() {} // Virtual Destructor for proper cleanup of derived classes
};
#endif