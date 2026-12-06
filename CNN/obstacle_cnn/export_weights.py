import tensorflow as tf
import numpy as np

# Load trained model
model = tf.keras.models.load_model("obstacle_model.keras")

# Layers containing trainable weights
layer_names = [
    "conv2d",
    "conv2d_1",
    "dense",
    "dense_1"
]

with open("cnn_weights.h", "w") as f:

    f.write("#ifndef CNN_WEIGHTS_H\n")
    f.write("#define CNN_WEIGHTS_H\n\n")

    for layer_name in layer_names:

        layer = model.get_layer(layer_name)
        weights = layer.get_weights()

        kernel = weights[0]
        bias = weights[1]

        # Convert names to C-friendly uppercase
        name = layer_name.upper()

        # Write kernel
        flat_kernel = kernel.flatten()

        f.write(
            f"const float {name}_WEIGHTS[{len(flat_kernel)}] = {{\n"
        )

        for i, value in enumerate(flat_kernel):
            f.write(f"{value:.8f}f")

            if i != len(flat_kernel) - 1:
                f.write(", ")

            if (i + 1) % 8 == 0:
                f.write("\n")

        f.write("\n};\n\n")

        # Write bias
        f.write(
            f"const float {name}_BIAS[{len(bias)}] = {{\n"
        )

        for i, value in enumerate(bias):
            f.write(f"{value:.8f}f")

            if i != len(bias) - 1:
                f.write(", ")

        f.write("\n};\n\n")

    f.write("#endif\n")

print("cnn_weights.h generated successfully")
