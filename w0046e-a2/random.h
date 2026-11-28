#pragma once

/// Assigns the seed for the rest of them to use
void SeedRandom(unsigned seed);

/// Produces an xorshift128 pseudo random number.
unsigned FastRandom();

/// Produces an xorshift128 psuedo based floating point random number in range 0..1
/// Note that this is not a truly random random number generator
float RandomFloat();

/// Produces an xorshift128 psuedo based floating point random number in range -1..1
/// Note that this is not a truly random random number generator
float RandomFloatNTP();