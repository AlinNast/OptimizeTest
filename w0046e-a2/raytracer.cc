#include "raytracer.h"
#include <random>
#include <algorithm>
#include "random.h"

//------------------------------------------------------------------------------
/**
*/
Raytracer::Raytracer(unsigned w, unsigned h, std::vector<Color>& frameBuffer, unsigned rpp, unsigned bounces) :
    frameBuffer(frameBuffer),
    rpp(rpp),
    bounces(bounces),
    width(w),
    height(h)
{
    // empty
}

//------------------------------------------------------------------------------
/**
*/
void
Raytracer::Raytrace()
{
   

    for (unsigned x = 0; x < this->width; ++x)
    {
        for (unsigned y = 0; y < this->height; ++y)
        {
            Color color;
            for (unsigned i = 0; i < this->rpp; ++i)
            {
                float u = ((float(x + RandomFloat()) * (1.0f / this->width)) * 2.0f) - 1.0f;
                float v = ((float(y + RandomFloat()) * (1.0f / this->height)) * 2.0f) - 1.0f;

                vec3 direction = vec3(u, v, -1.0f);
                direction = transform(direction, this->frustum);
                
                Ray* ray = new Ray(get_position(this->view), direction);
                color += this->TracePath(*ray, 0);
                delete ray;
            }

            // divide by number of samples per pixel, to get the average of the distribution
            color.r /= this->rpp;
            color.g /= this->rpp;
            color.b /= this->rpp;

            this->frameBuffer[y * this->width + x] += color;
        }
    }
}

//------------------------------------------------------------------------------
/**
 * @parameter n - the current bounce level
*/
Color
Raytracer::TracePath(Ray const& ray, unsigned n)
{

    this->raysTraced++; // my code

    vec3 hitPoint;
    vec3 hitNormal;
    Object* hitObject = nullptr;
    float distance = FLT_MAX;

    if (Raycast(ray, hitPoint, hitNormal, hitObject, distance, this->objects))
    {
        Ray scatteredRay = hitObject->ScatterRay(ray, hitPoint, hitNormal);
        if (n < this->bounces)
        {
            return hitObject->GetColor() * this->TracePath(scatteredRay, n + 1);
        }

        if (n == this->bounces)
        {
            return {0,0,0};
        }
    }

    return this->Skybox(ray.m);
}

//------------------------------------------------------------------------------
/**
*/
bool
Raytracer::Raycast(Ray const& ray, vec3& hitPoint, vec3& hitNormal, Object*& hitObject, float& distance, std::vector<Object*> const& world)
{
    bool isHit = false;
    HitResult closestHit;
    int numHits = 0;
    HitResult hit;

    // // First, sort the world objects
    // std::sort(world.begin(), world.end());

    // // then add all objects into a remaining objects set of unique objects, so that we don't trace against the same object twice
    // std::vector<Object*> uniqueObjects;
    // for (size_t i = 0; i < world.size(); ++i)
    // {
    //     Object* obj = world[i];
    //     std::vector<Object*>::iterator it = std::find_if(uniqueObjects.begin(), uniqueObjects.end(), 
    //             [obj](const auto& val)
    //             {
    //                 return (obj->GetName() == val->GetName() && obj->GetId() == val->GetId());
    //             }
    //         );

    //     if (it == uniqueObjects.end())
    //     {
    //         uniqueObjects.push_back(obj);
    //     }
    // }

    // while (world.size() > 0)
    // {
    //     auto objectIt = world.begin();
    //     Object* object = *objectIt;

    //     auto opt = object->Intersect(ray, closestHit.t);
    //     if (opt.HasValue())
    //     {
    //         hit = opt.Get();
    //         assert(hit.t < closestHit.t);
    //         closestHit = hit;
    //         closestHit.object = object;
    //         isHit = true;
    //         numHits++;
    //     }
    //     world.erase(objectIt);
    // }

    for (Object* object : world)
    {
        auto opt = object->Intersect(ray, closestHit.t);
        if (opt.HasValue())
        {
            hit = opt.Get();
            assert(hit.t < closestHit.t);
            closestHit = hit;
            closestHit.object = object;
            isHit = true;
            numHits++;
        }
    }

    hitPoint = closestHit.p;
    hitNormal = closestHit.normal;
    hitObject = closestHit.object;
    distance = closestHit.t;
    
    return isHit;
}


//------------------------------------------------------------------------------
/**
*/
void
Raytracer::Clear()
{
    for (auto& color : this->frameBuffer)
    {
        color.r = 0.0f;
        color.g = 0.0f;
        color.b = 0.0f;
    }
}

//------------------------------------------------------------------------------
/**
*/
void
Raytracer::UpdateMatrices()
{
    mat4 inverseView = inverse(this->view); 
    mat4 basis = transpose(inverseView);
    this->frustum = basis;
}

//------------------------------------------------------------------------------
/**
*/
Color
Raytracer::Skybox(vec3 const& direction)
{
    float t = static_cast<float>(0.5 * (direction.y + 1.0));
    vec3 vec = vec3(1.0, 1.0, 1.0) * static_cast<float>(1.0 - t) + vec3(0.5, 0.7, 1.0) * t;
    return {(float)vec.x, (float)vec.y, (float)vec.z};
}
