import tensorflow as tf
import numpy as np

# Load trained model
model = tf.keras.models.load_model("obstacle_model.keras")

# Image to test
image_path = "test.jpeg"

# Load and resize image
img = tf.keras.utils.load_img(
    image_path,
    target_size=(64, 64)
)

# Convert image to array
img_array = tf.keras.utils.img_to_array(img)

# Add batch dimension
img_array = np.expand_dims(img_array, axis=0)

# Predict
prediction = model.predict(img_array)[0][0]

print("Raw prediction:", prediction)

if prediction >= 0.5:
    print("OBSTACLE")
else:
    print("CLEAR")