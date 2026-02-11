#ifndef RAY_H
#define RAY_H

#include "vector3.h" 

class ray{
    public:
        vector3 origin;
        vector3 direction;

        ray() : origin(vector3()), direction(vector3(1,0,0)) {};
        ray(const vector3& origin, const vector3& direction) : origin(origin), direction(direction) {};

        vector3 at(float t) const {
            return origin + (direction * t); 
        }

};

#endif