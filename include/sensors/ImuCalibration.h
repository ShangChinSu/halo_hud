#pragma once


struct ImuAxisCalib
{
    float bias[3] = {0.0f, 0.0f, 0.0f};
    float scale_mat[3][3] = {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    };

    void apply(const float raw[3], float out[3]) const
    {
        float corrected[3] = {
            raw[0] - bias[0],
            raw[1] - bias[1],
            raw[2] - bias[2]
        };

        for (int row = 0; row < 3; ++row)
        {
            out[row] = scale_mat[row][0] * corrected[0]
                     + scale_mat[row][1] * corrected[1]
                     + scale_mat[row][2] * corrected[2];
        }
    }
};


struct ImuCalibration
{
    ImuAxisCalib accel;
    ImuAxisCalib gyro;
    ImuAxisCalib mag;
};
