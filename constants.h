#ifndef RTWEEKEND_H
#define RTWEEKEND_H

#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <cstdlib>
#include <random>

// C++ std uses

using std::make_shared;
using std::shared_ptr;

// constants

const double infinity = std::numeric_limits<double>::infinity();
const double pi = 3.1415926535897932385;

// helper functions

inline double degrees_to_radians(double degrees) {
    return degrees * pi / 180.0;
}

// each thread gets its own generator, so threads never share (and race on) RNG state.
// the main thread keeps the default seed, so the random scene in main.cpp is unchanged.
inline std::mt19937& random_generator() {
    thread_local std::mt19937 generator;
    return generator;
}

// reseed the calling thread's generator. the renderer does this per scanline so every
// row gets its own independent random stream, and the image is the same no matter how
// many threads render it or which thread takes which row.
inline void seed_random(unsigned int seed) {
    std::seed_seq seq{seed, 0x9E3779B9u};
    random_generator().seed(seq);
}

inline double random_double() {
    thread_local std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(random_generator());
}

inline double random_double(double min, double max) {
    // return random real in [min,max).
    return min + (max-min)*random_double();
}

// common headers

#include "color.h"
#include "ray.h"
#include "vec3.h"
#include "interval.h"

#endif