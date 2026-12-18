/**
 * @file    SimplexNoise.h
 * @brief   A Perlin Simplex Noise C++ Implementation (1D, 2D, 3D).
 *
 * Copyright (c) 2014-2018 Sebastien Rombauts (sebastien.rombauts@gmail.com)
 *
 * Distributed under the MIT License (MIT) (See accompanying file LICENSE.txt
 * or copy at http://opensource.org/licenses/MIT)
 */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define DEFAULT_NOISE_FREQUENCY 10.0f
#define DEFAULT_NOISE_AMPLITUDE 1.0f
#define DEFAULT_NOISE_LACUNARITY 2.0f
#define DEFAULT_NOISE_PERSISTENCE 0.5f

/**
 * @brief A Perlin Simplex Noise C++ Implementation (1D, 2D, 3D, 4D).
 */
typedef struct {
    // Parameters of Fractional Brownian Motion (fBm) : sum of N "octaves" of noise
    float mFrequency;   ///< Frequency ("width") of the first octave of noise (default to 1.0)
    float mAmplitude;   ///< Amplitude ("height") of the first octave of noise (default to 1.0)
    float mLacunarity;  ///< Lacunarity specifies the frequency multiplier between successive octaves (default to 2.0).
    float mPersistence; ///< Persistence is the loss of amplitude between successive octaves (usually 1/lacunarity)
} SimplexNoise_t;

// 1D Perlin simplex noise
float noise1d(float x);
// 2D Perlin simplex noise
float noise2d(float x, float y);
// 3D Perlin simplex noise
float noise3d(float x, float y, float z);

// Fractal/Fractional Brownian Motion (fBm) noise summation
float fractal1d(SimplexNoise_t *sn, size_t octaves, float x);   
float fractal2d(SimplexNoise_t *sn, size_t octaves, float x, float y);
float fractal3d(SimplexNoise_t *sn, size_t octaves, float x, float y, float z);


/**
 * Constructor of to initialize a fractal noise summation
 *
 * @param[in] frequency    Frequency ("width") of the first octave of noise (default to 1.0)
 * @param[in] amplitude    Amplitude ("height") of the first octave of noise (default to 1.0)
 * @param[in] lacunarity   Lacunarity specifies the frequency multiplier between successive octaves (default to 2.0).
 * @param[in] persistence  Persistence is the loss of amplitude between successive octaves (usually 1/lacunarity)
 */
SimplexNoise_t SimplexNoise_init(float frequency, float amplitude, float lacunarity, float persistence);
SimplexNoise_t SimplexNoise_init_default();

