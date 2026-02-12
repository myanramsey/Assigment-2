#ifndef TETRAHEDRON_H
#define TETRAHEDRON_H

#include "object.h"
#include "traingle.h" 
#include <vector>
#include <cmath> // Required for sin() and cos()

class tetrahedron : public Object {
public:
    std::vector<Triangle> faces;
    vector3 origin;
    float scale;     // New: Remember the size
    float rotationY; // New: Track the rotation angle (in radians)

    tetrahedron(vector3 center, float s, vector3 col) {
        this->origin = center;
        this->scale = s;
        this->color = col;
        this->rotationY = 0.0f; // Default to 0 rotation

        // Material properties
        this->ambientK = col * 0.2f;
        this->diffuseK = col;
        this->specularK = vector3(1, 1, 1);
        this->shininess = 10.0f;

        // Build the initial shape
        buildGeometry();
    }

    // Call this in your main loop to animate!
    void updateTransform(vector3 newPosition, float angleRadians) {
        this->origin = newPosition;
        this->rotationY = angleRadians;
        buildGeometry(); // Re-calculate the triangles with new settings
    }

    void buildGeometry() {
        faces.clear(); // Clear old triangles

        // 1. Define local vertices relative to (0,0,0)
        vector3 v[4] = {
            vector3(0, 1, 0),
            vector3(-0.943f, -0.333f, 0),
            vector3(0.471f, -0.333f, 0.816f),
            vector3(0.471f, -0.333f, -0.816f)
        };

        vector3 p[4];
        float cosT = std::cos(rotationY);
        float sinT = std::sin(rotationY);

        // 2. Transform each vertex
        for (int i = 0; i < 4; i++) {
            // A. Scale first
            vector3 scaled = v[i] * scale;

            // B. Rotate around Y-Axis
            // Formula: x' = x*cos - z*sin, z' = x*sin + z*cos
            float rX = scaled.x * cosT - scaled.z * sinT;
            float rZ = scaled.x * sinT + scaled.z * cosT;
            float rY = scaled.y;

            // C. Translate to origin
            p[i] = this->origin + vector3(rX, rY, rZ);
        }

        // 3. Rebuild the 4 faces
        faces.push_back(Triangle(p[0], p[1], p[2], color));
        faces.push_back(Triangle(p[0], p[2], p[3], color));
        faces.push_back(Triangle(p[0], p[3], p[1], color));
        faces.push_back(Triangle(p[1], p[3], p[2], color));
    }
    
    bool intersect(const ray& r, float &t_closest, vector3& hitNormal) const override {
        bool hitAnything = false;
        // Iterate through all 4 triangular faces
        for (int i = 0; i < 4; i++) {
            if (faces[i].intersect(r, t_closest)) {
                hitNormal = faces[i].normal;
                hitAnything = true;
            }
        }
        return hitAnything;
    }
};

#endif