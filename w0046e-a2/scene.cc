#include "scene.h"
#include "sphere.h"
#include "material.h"
#include "random.h"

void BuildScene(Raytracer& rt, unsigned sphereCount)
{
    // ground
    Material* groundMaterial = new Material();
    groundMaterial->type = "Lambertian";
    groundMaterial->color = { 0.5,0.5,0.5 };
    groundMaterial->roughness = 0.3f;
    Sphere* groundSphere = new Sphere(1000, { 0,-1000, -1 }, groundMaterial);
    rt.AddObject(groundSphere);

    // each iteration adds one Lambertian, one Conductor and one Dielectric sphere
    for (unsigned it = 0; it < sphereCount / 3; it++)
    {
        {
            Material* mat = new Material();
            mat->type = "Lambertian";
            float r = RandomFloat();
            float g = RandomFloat();
            float b = RandomFloat();
            mat->color = { r,g,b };
            mat->roughness = RandomFloat();
            const float span = 10.0f;
            Sphere* ground = new Sphere(
                RandomFloat() * 0.7f + 0.2f,
                {
                    RandomFloatNTP() * span,
                    RandomFloat() * span + 0.2f,
                    RandomFloatNTP() * span
                },
                mat);
            rt.AddObject(ground);
        }{
            Material* mat = new Material();
            mat->type = "Conductor";
            float r = RandomFloat();
            float g = RandomFloat();
            float b = RandomFloat();
            mat->color = { r,g,b };
            mat->roughness = RandomFloat();
            const float span = 30.0f;
            Sphere* ground = new Sphere(
                RandomFloat() * 0.7f + 0.2f,
                {
                    RandomFloatNTP() * span,
                    RandomFloat() * span + 0.2f,
                    RandomFloatNTP() * span
                },
                mat);
            rt.AddObject(ground);
        }{
            Material* mat = new Material();
            mat->type = "Dielectric";
            float r = RandomFloat();
            float g = RandomFloat();
            float b = RandomFloat();
            mat->color = { r,g,b };
            mat->roughness = RandomFloat();
            mat->refractionIndex = 1.65f;
            const float span = 25.0f;
            Sphere* ground = new Sphere(
                RandomFloat() * 0.7f + 0.2f,
                {
                    RandomFloatNTP() * span,
                    RandomFloat() * span + 0.2f,
                    RandomFloatNTP() * span
                },
                mat);
            rt.AddObject(ground);
        }
    }
}