#include "vector3.h"
#include "ray.h"

namespace Raytracer{
    enum class CameraMode { PERSPECTIVE, ORTHOGRAPHIC };
    
    class Camera{
        public:
            CameraMode mode;

            // Camera Control Variables
            float camRadius;
            float camYaw;
            float camPitch;

            // Camera Vectors
            vector3 eye;
            vector3 center;
            vector3 up;
            vector3 w, u, v; // Camera Basis Vectors

            // Constructor
            Camera(vector3 centerPos = vector3(0.0f, 0.0f, 0.0f)){
                mode = CameraMode::PERSPECTIVE;

                camRadius = 3.0f;
                camYaw    = 0.0f;
                camPitch  = 0.0f;
            
                center = centerPos;
                up = vector3(0, 1, 0);
            
                // Calculate initial position
                UpdateView();
            }

            void UpdateView() {
               // Caculate Eye Position based on Spherical Coordinates
                eye.x = camRadius * cos(camPitch) * sin(camYaw);
                eye.y = camRadius * sin(camPitch);
                eye.z = (camRadius * cos(camPitch) * cos(camYaw)) + center.z;

                // Recalculate Camera Basis Vectors
                w = (eye - center).normalize();
                u = up.crossProduct(w).normalize();
                v = w.crossProduct(u);
            }


            ray generateRay(float u_coor, float v_coor) {
                if(mode == CameraMode::PERSPECTIVE) {
                    vector3 rayDirection = (w * -1.0f + u * u_coor + v * v_coor).normalize();
                    return ray(eye, rayDirection);
                } 
                else { // ORTHOGRAPHIC
                    vector3 rayDirection = w * -1.0f; 
                    vector3 rayOrigin = eye + (u * u_coor) + (v * v_coor);
                    return ray(rayOrigin, rayDirection);
                }
            }

            void ToggleMode() {
                // Switch between Perspective and Orthographic modes 
                // If Mode is Perspective, switch to Orthographic, and vice versa
                mode = (mode == CameraMode::PERSPECTIVE) ? CameraMode::ORTHOGRAPHIC : CameraMode::PERSPECTIVE;
            }
    };

}