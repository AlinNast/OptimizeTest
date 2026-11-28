#include "random.h"


static unsigned rngX = 123456789;
static unsigned rngY = 362436069;
static unsigned rngZ = 521288629;
static unsigned rngW = 88675123;
//------------------------------------------------------------------------------
/**
	XorShift128 implementation.
*/
unsigned
FastRandom()
{
	unsigned t = rngX ^ (rngX << 11);
    rngX = rngY;
    rngY = rngZ;
    rngZ = rngW;
    return rngW = rngW ^ (rngW >> 19) ^ (t ^ (t >> 8));
}

//------------------------------------------------------------------------------
/**
    Thanks to Nic Werneck (https://xor0110.wordpress.com/2010/09/24/how-to-generate-floating-point-random-numbers-efficiently/)
*/
float
RandomFloat()
{
    static union
    {
        unsigned int i;
        float f;
    } r;
    r.i = FastRandom() & 0x007fffff | 0x3f800000;
    return r.f - 1.0f;
}

//------------------------------------------------------------------------------
/**
*/
float
RandomFloatNTP()
{
    static union
    {
        unsigned int i;
        float f;
    } r;
    r.i = FastRandom() & 0x007fffff | 0x40000000;
    return r.f - 3.0f;
}


void SeedRandom(unsigned seed)
{
    rngX = seed;
    rngY = 362436069;
    rngZ = 521288629;
    rngW = 88675123;
}
