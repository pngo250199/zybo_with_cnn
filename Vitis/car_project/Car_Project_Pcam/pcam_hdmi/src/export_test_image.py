import tensorflow as tf
import numpy as np

image_path = "test1.jpeg"

img = tf.keras.utils.load_img(
    image_path,
    target_size=(64, 64)
)

img_array = tf.keras.utils.img_to_array(img)
img_array = img_array.astype(np.uint8).flatten()

with open("test_image.h", "w") as f:
    f.write("#ifndef TEST_IMAGE_H\n")
    f.write("#define TEST_IMAGE_H\n\n")

    f.write(
        f"const unsigned char TEST_IMAGE[{len(img_array)}] = {{\n"
    )

    for i, value in enumerate(img_array):
        f.write(str(value))

        if i != len(img_array) - 1:
            f.write(", ")

        if (i + 1) % 24 == 0:
            f.write("\n")

    f.write("\n};\n\n")
    f.write("#endif\n")

print("test_image.h generated successfully")
