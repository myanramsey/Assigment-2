#ifndef TETRAHEDRON_H
#define TETRAHEDRON_H

#include "vector3.h"
#include "traingle.h" // Updated include name
#include <vector>

class tetrahedron
{
public:
    std::vector<Triangle> faces;

    tetrahedron(const vector3 top, const vector3 frontLeft, const vector3 frontRight, const vector3 back, const vector3 color) {
        
        // Debug Colors so you can tell faces apart
        vector3 cTop   = color;
        vector3 cLeft  = vector3(1.0f,0.0f,0.0f);
        vector3 cRight = vector3(0.0f,1.0f,0.0f);
        vector3 cBot   = vector3(0.0f,0.0f,1.0f);

        // Ensure Counter-Clockwise (CCW) Winding for outward normals
        
        // Face 1: Front (Top -> Left -> Right)
        faces.push_back(Triangle(top, frontLeft, frontRight, cTop));
        
        // Face 2: Right Side (Top -> Right -> Back)
        faces.push_back(Triangle(top, frontRight, back, cRight));

        // Face 3: Left Side (Top -> Back -> Left) 
        faces.push_back(Triangle(top, back, frontLeft, cLeft));

        // Face 4: Bottom (Left -> Back -> Right) -- Normals pointing Down/Out
        faces.push_back(Triangle(frontLeft, back, frontRight, cBot));
    }
    
    // This loop logic is correct now that Triangle::intersect checks t_closest!
    bool intersect(const ray& r, float &t_closest, vector3& hitColor) const {
        bool hitAnything = false;

        for (int i = 0; i < 4; i++) {
            if (faces[i].intersect(r, t_closest)) {
                hitColor = faces[i].rgbColor;
                hitAnything = true;
            }
        }
        return hitAnything;
    }
};

#endif