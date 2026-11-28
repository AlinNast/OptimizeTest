#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "raytracer.h"
#include "scene.h"
#include "random.h"
#include <chrono>

/// a struct with the settings and the fellow defaults
struct TestOptions
{
    unsigned width = 200;
    unsigned height = 100;
    unsigned raysPerPixel = 1;
    unsigned bounces = 5;
    unsigned sphereCount = 36;
    unsigned seed = 123456789;
    const char* outputFile = nullptr;   // nullptr = don't write an image -- will update later
};


/// @brief Helper to print when the --help flag is called
/// @param exe 
static void PrintUsage(const char* exe)
{
    printf("Usage: %s [options]\n", exe);
    printf("  -w, --width <n>      image width            (default 200)\n");
    printf("  -h, --height <n>     image height           (default 100)\n");
    printf("  -r, --rays <n>       rays per pixel         (default 1)\n");
    printf("  -b, --bounces <n>    max bounces            (default 5)\n");
    printf("  -s, --spheres <n>    number of spheres      (default 36)\n");
    printf("  -o, --output <file>  write image to file    (default: none)\n");
    printf("      --seed <n>       random seed            (default 123456789)\n");
    printf("      --help           show this message\n");
}

// Reads the value after a flag as a positive number. Returns false if missing or invalid.
static bool ReadUnsigned(int argc, char** argv, int& i, unsigned& out)
{
    if (i + 1 >= argc) // nothing after the flag
    {
        printf("Missing value after %s\n", argv[i]);
        return false;
    }
    char* end = nullptr;
    unsigned long value = strtoul(argv[i + 1], &end, 10); // converts the number text to actual number
    if (end == argv[i + 1] || *end != '\0' || value == 0)// validity check on the value
    {
        printf("Invalid value '%s' for %s (expected a positive integer)\n", argv[i + 1], argv[i]);
        return false;
    }
    out = (unsigned)value; // if it works assign it to the out (a reference so the function can use the bool for validity)
    i++;    
    return true;
}

static bool ParseArgs(int argc, char** argv, TestOptions& opt)
{
    // 0 is the program name so it starts with 1
    for (int i = 1; i < argc; i++)
    {
        const char* a = argv[i];
        if (!strcmp(a, "-w") || !strcmp(a, "--width")) // !strcmp(...) reads "is equal"
        {
            if (!ReadUnsigned(argc, argv, i, opt.width)) return false;
        }
        else if (!strcmp(a, "-h") || !strcmp(a, "--height")) // !strcmp is used to read both the short and the long flag
        {
            if (!ReadUnsigned(argc, argv, i, opt.height)) return false; // if a flag is true, Read unsigned writes on the opt that are sent as a ref
        }
        else if (!strcmp(a, "-r") || !strcmp(a, "--rays"))
        {
            if (!ReadUnsigned(argc, argv, i, opt.raysPerPixel)) return false;
        }
        else if (!strcmp(a, "-b") || !strcmp(a, "--bounces"))
        {
            if (!ReadUnsigned(argc, argv, i, opt.bounces)) return false;
        }
        else if (!strcmp(a, "-s") || !strcmp(a, "--spheres"))
        {
            if (!ReadUnsigned(argc, argv, i, opt.sphereCount)) return false;
        }
        else if (!strcmp(a, "-o") || !strcmp(a, "--output"))
        {
            if (i + 1 >= argc) { printf("Missing value after %s\n", a); return false; }
            opt.outputFile = argv[++i];
        }
        else if (!strcmp(a, "--seed"))
        {
            if (!ReadUnsigned(argc, argv, i, opt.seed)) return false;
        }
        else
        {
            if (strcmp(a, "--help") != 0)
                printf("Unknown argument: %s\n", a);
            return false;   // caller prints usage
        }
    }
    return true;
}

int main(int argc, char** argv)
{
    TestOptions opt; // create the options
    if (!ParseArgs(argc, argv, opt)) // this happens in the case where help is called
    {
        PrintUsage(argv[0]);
        return 1;
    }

    // print the settings to be sure
    printf("Settings: %ux%u, %u rays/pixel, %u bounces, %u spheres\n", opt.width, opt.height, opt.raysPerPixel, opt.bounces, opt.sphereCount);

    // no window, so an array of pixels(with theri colour) of the size set
    std::vector<Color> framebuffer(opt.width * opt.height);

    SeedRandom(opt.seed);
    // build the ray tracer like the other main
    Raytracer rt(opt.width, opt.height, framebuffer, opt.raysPerPixel, opt.bounces);
    BuildScene(rt, opt.sphereCount); // call the thing from my scene file 

    // Simulate the Camera, mat 4 is 16 floats
    // set to identity matrix
    mat4 camera = { 1,0,0,0,
                    0,1,0,0,
                    0,0,1,0,
                    0,0,0,1 };
    // (x=0, y=1, z=10)
    camera.m30 = 0.0f;
    camera.m31 = 1.0f;
    camera.m32 = 10.0f;
    rt.SetViewMatrix(camera); // looks down -z

    // calculates teh delta time between frames
    auto start = std::chrono::steady_clock::now();
    rt.Raytrace();                                  // the actual render, one frame.
    auto end = std::chrono::steady_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    double mediumRays = (rt.raysTraced / 1.0e6) / seconds;

    
    printf("Time:  %.3f s\n", seconds);
    printf("Rays:  %llu\n", rt.raysTraced);
    printf("Speed: %.3f MRays/s\n", mediumRays);


    // only works with small values, big ones freze my pc
    Color center = framebuffer[(opt.height / 2) * opt.width + opt.width / 2]; // the pixel at the center
    printf("Center pixel: %.3f %.3f %.3f\n", center.r, center.g, center.b);
    return 0;
}