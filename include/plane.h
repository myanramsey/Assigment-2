#ifndef PLANE_H
#define PLANE_H

#include "object.h"


class plane : public Object {
public:
    vector3 origin;
    vector3 normal;

    plane(vector3 o, vector3 n, vector3 col) : origin(o), normal(n) {
        this->color = col;
        
        // Material Properties
        this->ambientK = col * 0.2f;
        this->diffuseK = col;
        this->specularK = vector3(1,1,1); // Shiny white highlights
        this->shininess = 50.0f;
        
        // Default Glazing Settings
        this->isGlazed = false;
        this->reflectivity = 0.0f;
    }

    // Intersect Formula: (origin - rayOrigin) . normal / (rayDir . normal)
    bool intersect(const ray& r, float &t_closest, vector3& n) const override {
        // 1. Check if ray is parallel to the plane
        float denominator = r.direction.dotProduct(normal);

        // If denominator is close to 0, ray is parallel (no hit)
        if (std::abs(denominator) < 1e-6) return false;

        // 2. Calculate distance 't'
        vector3 rayToOrigin = origin - r.origin;
        float t = rayToOrigin.dotProduct(normal) / denominator;

        // 3. Valid Hit Check
        if (t > 0.001f && t < t_closest) {
            t_closest = t;
            n = normal; // The normal of a plane is always the same!
            return true;
        }
        return false;
    }
};

#endif