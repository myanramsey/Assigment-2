#ifndef TRIANGLE_H // Fixed Typo
#define TRIANGLE_H

#include "vector3.h"
#include "ray.h"
#include <cmath>

class Triangle { 
public: 
    vector3 v0, v1, v2; 
    vector3 rgbColor;
    vector3 normal; // Store normal

    Triangle(const vector3& vertex0, const vector3& vertex1, const vector3& vertex2, const vector3& color) 
        : v0(vertex0), v1(vertex1), v2(vertex2), rgbColor(color) {
        
        // Calculate Normal
        vector3 edge1 = v1 - v0;
        vector3 edge2 = v2 - v0;
        normal = edge1.crossProduct(edge2).normalize();
    }
    
    bool intersect(const ray& r, float &t_closest) const {
        // Check alignment
        float denominator = normal.dotProduct(r.direction);

        // If denominator is close to 0, ray is parallel
        if (std::abs(denominator) < 1e-6f) return false;

        // 2. Calculate Distance 't'
        // Formula: t = (v0 - origin) . normal / denominator
        vector3 refToRayOrigin = v0 - r.origin;
        float t = refToRayOrigin.dotProduct(normal) / denominator;


        // Check two things:
        // A. Is t positive? (Is it in front of the camera?)
        // B. Is t smaller than t_closest? (Is it closer than what we've already hit?)
        if (t < 0.001f || t > t_closest) return false;
        // --- CRITICAL FIX END ---

        // 3. Inside-Outside Test
        vector3 x = r.at(t); 

        // Edge 0 (v0 -> v1)
        vector3 edge0 = v1 - v0;
        vector3 vp0 = x - v0;
        if (edge0.crossProduct(vp0).dotProduct(normal) < 0) return false;

        // Edge 1 (v1 -> v2)
        vector3 edge1 = v2 - v1;
        vector3 vp1 = x - v1;
        if (edge1.crossProduct(vp1).dotProduct(normal) < 0) return false;

        // Edge 2 (v2 -> v0)
        vector3 edge2 = v0 - v2;
        vector3 vp2 = x - v2;
        if (edge2.crossProduct(vp2).dotProduct(normal) < 0) return false;

        // If we survived, we are the new closest hit!
        t_closest = t;
        return true;   
    }
};

#endif