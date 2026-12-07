#include "cnn.h"
#include "cnn_weights.h"

#include <math.h>
#include <float.h>

#define INPUT_W 64
#define INPUT_H 64
#define INPUT_C 3

#define CONV1_W 62
#define CONV1_H 62
#define CONV1_C 16

#define POOL1_W 31
#define POOL1_H 31
#define POOL1_C 16

#define CONV2_W 29
#define CONV2_H 29
#define CONV2_C 32

#define POOL2_W 14
#define POOL2_H 14
#define POOL2_C 32

#define FLATTEN_SIZE (14 * 14 * 32)
#define DENSE_SIZE 16


// Large buffers are static so they do not use the stack
static float conv1_out[CONV1_W * CONV1_H * CONV1_C];

static float pool1_out[
    POOL1_W * POOL1_H * POOL1_C
];

static float conv2_out[
    CONV2_W * CONV2_H * CONV2_C
];

static float pool2_out[
    POOL2_W * POOL2_H * POOL2_C
];

static float dense_out[DENSE_SIZE];


static float relu(float x)
{
    if (x > 0.0f)
        return x;

    return 0.0f;
}


float cnn_predict(const unsigned char *image)
{
    // ==================================================
    // Conv2D #1
    // 64x64x3 -> 62x62x16
    // ==================================================

    for (int y = 0; y < CONV1_H; y++)
    {
        for (int x = 0; x < CONV1_W; x++)
        {
            for (int oc = 0; oc < CONV1_C; oc++)
            {
                float sum = CONV2D_BIAS[oc];

                for (int ky = 0; ky < 3; ky++)
                {
                    for (int kx = 0; kx < 3; kx++)
                    {
                        for (int ic = 0; ic < INPUT_C; ic++)
                        {
                            int input_index =
                                (((y + ky) * INPUT_W +
                                  (x + kx)) *
                                     INPUT_C) +
                                ic;

                            int weight_index =
                                ((((ky * 3 + kx) *
                                       INPUT_C +
                                   ic) *
                                      CONV1_C) +
                                 oc);

                            float pixel =
                                ((float)image[input_index])
                                / 255.0f;

                            sum +=
                                pixel *
                                CONV2D_WEIGHTS[
                                    weight_index];
                        }
                    }
                }

                int output_index =
                    ((y * CONV1_W + x) *
                         CONV1_C) +
                    oc;

                conv1_out[output_index] =
                    relu(sum);
            }
        }
    }


    // ==================================================
    // MaxPool #1
    // 62x62x16 -> 31x31x16
    // ==================================================

    for (int y = 0; y < POOL1_H; y++)
    {
        for (int x = 0; x < POOL1_W; x++)
        {
            for (int c = 0; c < POOL1_C; c++)
            {
                float max_value = -FLT_MAX;

                for (int py = 0; py < 2; py++)
                {
                    for (int px = 0; px < 2; px++)
                    {
                        int index =
                            ((((y * 2) + py) *
                                  CONV1_W +
                              ((x * 2) + px)) *
                                 CONV1_C) +
                            c;

                        if (conv1_out[index] >
                            max_value)
                        {
                            max_value =
                                conv1_out[index];
                        }
                    }
                }

                int output_index =
                    ((y * POOL1_W + x) *
                         POOL1_C) +
                    c;

                pool1_out[output_index] =
                    max_value;
            }
        }
    }


    // ==================================================
    // Conv2D #2
    // 31x31x16 -> 29x29x32
    // ==================================================

    for (int y = 0; y < CONV2_H; y++)
    {
        for (int x = 0; x < CONV2_W; x++)
        {
            for (int oc = 0; oc < CONV2_C; oc++)
            {
                float sum =
                    CONV2D_1_BIAS[oc];

                for (int ky = 0; ky < 3; ky++)
                {
                    for (int kx = 0; kx < 3; kx++)
                    {
                        for (int ic = 0;
                             ic < POOL1_C;
                             ic++)
                        {
                            int input_index =
                                (((y + ky) *
                                      POOL1_W +
                                  (x + kx)) *
                                     POOL1_C) +
                                ic;

                            int weight_index =
                                ((((ky * 3 + kx) *
                                       POOL1_C +
                                   ic) *
                                      CONV2_C) +
                                 oc);

                            sum +=
                                pool1_out[
                                    input_index] *
                                CONV2D_1_WEIGHTS[
                                    weight_index];
                        }
                    }
                }

                int output_index =
                    ((y * CONV2_W + x) *
                         CONV2_C) +
                    oc;

                conv2_out[output_index] =
                    relu(sum);
            }
        }
    }


    // ==================================================
    // MaxPool #2
    // 29x29x32 -> 14x14x32
    // ==================================================

    for (int y = 0; y < POOL2_H; y++)
    {
        for (int x = 0; x < POOL2_W; x++)
        {
            for (int c = 0; c < POOL2_C; c++)
            {
                float max_value = -FLT_MAX;

                for (int py = 0; py < 2; py++)
                {
                    for (int px = 0; px < 2; px++)
                    {
                        int index =
                            ((((y * 2) + py) *
                                  CONV2_W +
                              ((x * 2) + px)) *
                                 CONV2_C) +
                            c;

                        if (conv2_out[index] >
                            max_value)
                        {
                            max_value =
                                conv2_out[index];
                        }
                    }
                }

                int output_index =
                    ((y * POOL2_W + x) *
                         POOL2_C) +
                    c;

                pool2_out[output_index] =
                    max_value;
            }
        }
    }


    // ==================================================
    // Dense
    // 6272 -> 16
    // ==================================================

    for (int o = 0; o < DENSE_SIZE; o++)
    {
        float sum = DENSE_BIAS[o];

        for (int i = 0;
             i < FLATTEN_SIZE;
             i++)
        {
            int weight_index =
                i * DENSE_SIZE + o;

            sum +=
                pool2_out[i] *
                DENSE_WEIGHTS[
                    weight_index];
        }

        dense_out[o] = relu(sum);
    }


    // ==================================================
    // Final Dense
    // 16 -> 1
    // ==================================================

    float output =
        DENSE_1_BIAS[0];

    for (int i = 0;
         i < DENSE_SIZE;
         i++)
    {
        output +=
            dense_out[i] *
            DENSE_1_WEIGHTS[i];
    }


    // Sigmoid
    float prediction =
        1.0f /
        (1.0f + expf(-output));

    return prediction;
}

float cnn_predict_neon(
    const unsigned char *image
)
{
    return cnn_predict(image);
}