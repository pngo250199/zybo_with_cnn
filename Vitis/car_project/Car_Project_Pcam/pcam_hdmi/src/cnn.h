#ifndef CNN_H
#define CNN_H

float cnn_predict(
    const unsigned char *image
);

float cnn_predict_neon(
    const unsigned char *image
);

#endif