#pragma once
#include "raytracer.h"

// Fills the raytracer with a ground sphere plus roughly `sphereCount` random spheres.
void BuildScene(Raytracer& rt, unsigned sphereCount);