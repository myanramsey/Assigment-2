#ifndef SPHERE_H
#define SPHERE_H

#include "object.h"

class sphere : public Object {

public:
float radius; 
vector3 origin; 

// Constructors
sphere(float r, vector3 o, vector3 rgb, vector3 amb, float shine) 
: radius(r), origin(o) {
    // Set properties inherited from Object
    this->color = rgb;
    this->ambientK = amb;        // Use the custom ambient
    this->diffuseK = rgb;        // Usually diffuse is same as base color
    this->specularK = vector3(1.0f, 1.0f, 1.0f); // White highlights
    this->shininess = shine;
}

// Methods
bool intersect(const ray& r, float &t_closest, vector3& normal) const override {
        vector3 centerToRay = r.origin - origin; 
        float A = r.direction.dotProduct(r.direction);
        float B = 2.0f * r.direction.dotProduct(centerToRay);
        float C = centerToRay.dotProduct(centerToRay) - (radius * radius);
        float discriminant = (B * B) - (4 * A * C); 

        if (discriminant < 0) return false; 

        float sqrtD = std::sqrt(discriminant);
        float t1 = (-B - sqrtD) / (2.0f * A);
        float t2 = (-B + sqrtD) / (2.0f * A);

        float t_hit = -1.0f;

        // Find smallest valid t
        if (t1 > 0.001f && t1 < t_closest) t_hit = t1;
        if (t2 > 0.001f && t2 < t_closest) {
            if (t_hit < 0.0f || t2 < t_hit) t_hit = t2;
        }

        if (t_hit > 0.001f) {
            t_closest = t_hit;
            // Calculate Normal: (HitPoint - Center).normalize()
            vector3 hitPoint = r.origin + r.direction * t_closest;
            normal = (hitPoint - origin).normalize();
            return true;
        }
        return false;
    }
}; 

#endif 