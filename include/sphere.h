#ifndef SPHERE_H
#define SPHERE_H

#include "object.h"

class sphere{
    public:
        float radius; 
        vector3 origin; 
        vector3 rgbColor;

        vector3 ambientLightK; // Ambient Light Coefficient
        float specularLightK; // Specular Light Coefficient (Not used in this assignment, but added for future expansion)

        // Constructors
        sphere() : radius(1.0f), origin(vector3()), rgbColor(vector3(1.0f, 1.0f, 1.0f)) {}; // Sphere @ origin with radius 1 and white color
        sphere(float r, const vector3& o, const vector3& color, const vector3 la, const float ks) : radius(r), origin(o), rgbColor(color), ambientLightK(la), specularLightK(ks) {};

        // Methods
        bool intersect(const ray& r, float &t_closest) const {
            // Ray-Sphere Intersection Test use discriminant method!
            // Vector from sphere center to ray origin -> L
            vector3 centerToRay = r.origin - origin; 

            // Coefficients for quadratic equation
            // A = d * d 
            float A = r.direction.dotProduct(r.direction);
            // B = 2d * (L)
            float B = 2.0f * r.direction.dotProduct(centerToRay);
            // C = L * L - r^2
            float C = centerToRay.dotProduct(centerToRay) - (radius * radius);

            // Discriminant
            float discriminant =( B * B) - (4 * A * C); 

            if (discriminant < 0) {
                return false; // No intersection
            } 
            else {
                // Compute the two possible intersection distances along the ray
                float sqrtDiscriminant = std::sqrt(discriminant);
                float t1 = (-B - sqrtDiscriminant) / (2.0f * A);
                float t2 = (-B + sqrtDiscriminant) / (2.0f * A);

                // Check if either intersection is within the valid range
                if (t1 >= 0.001f && t1 <= t_closest) {
                    t_closest = t1;
                    return true; // Intersection at t1
                }
                if (t2 >= 0.001f && t2 <= t_closest) {
                    t_closest = t2;
                    return true; // Intersection at t2
                }
                return false; // Intersections are out of range
            }
        }
        vector3 getNormal(const vector3& point) const {
            // Normal is the vector from the sphere center to the point of intersection, normalized
            return (point - origin).normalize();
        }





}; 







#endif 