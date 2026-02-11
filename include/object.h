#ifndef OBJECT_H
#define OBJECT_H

#include "vector3.h"
#include "ray.h"

class Object {
public:
    // Material Properties
    vector3 color;
    vector3 ka, kd, ks; // Ambient, Diffuse, Specular coefficients
    float shininess;

    Object() : color(1,1,1), ka(0.1,0.1,0.1), kd(0.8,0.8,0.8), ks(1,1,1), shininess(50) {}

    // Pure Virtual Function: Children MUST implement this!
    virtual bool intersect(const ray& r, float& t_closest, vector3& n) const = 0;

    ~Object() {} // Virtual Destructor for proper cleanup of derived classes
};
#endif