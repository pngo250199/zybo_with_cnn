import tensorflow as tf
from tensorflow.keras import layers, models

# Image settings
IMG_SIZE = (64, 64)
BATCH_SIZE = 2

data_augmentation = tf.keras.Sequential([
    layers.RandomFlip("horizontal"),
    layers.RandomRotation(0.1),
    layers.RandomZoom(0.1),
])

# Load training data
train_ds = tf.keras.utils.image_dataset_from_directory(
    "dataset",
    validation_split=0.25,
    subset="training",
    seed=123,
    image_size=IMG_SIZE,
    batch_size=BATCH_SIZE
)

# Load validation data
val_ds = tf.keras.utils.image_dataset_from_directory(
    "dataset",
    validation_split=0.25,
    subset="validation",
    seed=123,
    image_size=IMG_SIZE,
    batch_size=BATCH_SIZE
)

print("Classes:", train_ds.class_names)

# Normalize pixels from 0-255 to 0-1
normalization = layers.Rescaling(1.0 / 255)

# Small CNN
model = models.Sequential([
    layers.Input(shape=(64, 64, 3)),

    data_augmentation,
    normalization,

    layers.Conv2D(16, 3, activation="relu"),
    layers.MaxPooling2D(),

    layers.Conv2D(32, 3, activation="relu"),
    layers.MaxPooling2D(),

    layers.Flatten(),

    layers.Dense(16, activation="relu"),

    layers.Dense(1, activation="sigmoid")
])

# Compile model
model.compile(
    optimizer="adam",
    loss="binary_crossentropy",
    metrics=["accuracy"]
)

# Train
model.fit(
    train_ds,
    validation_data=val_ds,
    epochs=15
)

# Save model
model.save("obstacle_model.keras")

print("Training complete.")