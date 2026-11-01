
from pathlib import Path
import time

import cv2
import mediapipe as mp
import numpy as np

from Boid import Boid, Flock


# Simulation configuration.
width, height = 1200, 800
fps = 30
num_boids = 100

# Gesture recognition configuration.
MODEL_PATH = Path(__file__).parent / "gesture_recognizer.task"
CAMERA_INDEX = 0

# Attraction strength is configured in Boid.py.
# Only a closed fist activates the target.


def get_hand_target(landmarks, width, height):
    """
    Estimate the palm center from hand landmarks and convert
    normalized MediaPipe coordinates to simulation coordinates.
    """
    palm_indices = [0, 5, 9, 13, 17]

    x = np.mean([
        landmarks[i].x for i in palm_indices
    ]) * width

    y = np.mean([
        landmarks[i].y for i in palm_indices
    ]) * height

    return np.array([x, y], dtype=float)


def main():
    if not MODEL_PATH.exists():
        raise FileNotFoundError(
            f"MediaPipe model not found: {MODEL_PATH}"
        )

    # Initialize the flock.
    boids = [Boid() for _ in range(num_boids)]
    flock = Flock(boids)

    flock.randomize_positions(width, height)
    flock.randomize_colors()

    # Keep boids inside the simulation window.
    flock.border_uppper_left = np.array([0, 0])
    flock.border_lower_right = np.array([width, height])

    # Initialize webcam.
    camera = cv2.VideoCapture(CAMERA_INDEX)

    if not camera.isOpened():
        raise RuntimeError(
            "Could not open webcam. Check CAMERA_INDEX."
        )

    # Initialize MediaPipe Gesture Recognizer.
    BaseOptions = mp.tasks.BaseOptions
    GestureRecognizer = mp.tasks.vision.GestureRecognizer
    GestureRecognizerOptions = (
        mp.tasks.vision.GestureRecognizerOptions
    )
    RunningMode = mp.tasks.vision.RunningMode

    options = GestureRecognizerOptions(
        base_options=BaseOptions(
            model_asset_path=str(MODEL_PATH)
        ),
        running_mode=RunningMode.VIDEO,
        num_hands=1,
    )

    # # Set up video recording for the simulation.
    # fourcc = cv2.VideoWriter_fourcc(*"mp4v")
    # video = cv2.VideoWriter(
    #     "boids_simulation.mp4",
    #     fourcc,
    #     fps,
    #     (width, height),
    # )

    # if not video.isOpened():
    #     camera.release()
    #     raise RuntimeError("Could not create output video.")

    target_position = None
    gesture_name = "NO HAND"

    try:
        with GestureRecognizer.create_from_options(
            options
        ) as recognizer:

            while True:
                success, camera_frame = camera.read()

                if not success:
                    print("Could not read webcam frame.")
                    break

                # Mirror the camera image for intuitive control.
                camera_frame = cv2.flip(camera_frame, 1)

                # MediaPipe expects an RGB image.
                rgb_frame = cv2.cvtColor(
                    camera_frame,
                    cv2.COLOR_BGR2RGB,
                )

                mp_image = mp.Image(
                    image_format=mp.ImageFormat.SRGB,
                    data=rgb_frame,
                )

                # VIDEO mode requires monotonically increasing
                # timestamps in milliseconds.
                timestamp_ms = time.monotonic_ns() // 1_000_000

                result = recognizer.recognize_for_video(
                    mp_image,
                    timestamp_ms,
                )

                target_position = None
                gesture_name = "NO HAND"

                # Process the first detected hand.
                if result.hand_landmarks:
                    landmarks = result.hand_landmarks[0]

                    # Estimate the palm center.
                    palm = get_hand_target(
                        landmarks,
                        width,
                        height,
                    )

                    # Show the estimated palm center in the
                    # webcam window.
                    palm_camera_x = int(
                        palm[0] / width * camera_frame.shape[1]
                    )
                    palm_camera_y = int(
                        palm[1] / height * camera_frame.shape[0]
                    )

                    cv2.circle(
                        camera_frame,
                        (palm_camera_x, palm_camera_y),
                        10,
                        (0, 255, 255),
                        -1,
                    )

                    # Read the gesture classification.
                    if result.gestures and result.gestures[0]:
                        gesture_name = (
                            result.gestures[0][0].category_name
                        )

                    # A closed fist attracts the flock.
                    if gesture_name == "Closed_Fist":
                        target_position = palm

                # Update every boid.
                simulation = np.zeros(
                    (height, width, 3),
                    dtype=np.uint8,
                )

                for boid in flock.boids:
                    flock.update_boid(
                        boid,
                        target_position=target_position,
                    )

                # Draw the boids.
                for boid in flock.boids:
                    x = int(boid.position[0])
                    y = int(boid.position[1])

                    cv2.circle(
                        simulation,
                        (x, y),
                        3,
                        boid.color,
                        -1,
                    )

                # Display the active control state.
                if target_position is not None:
                    status = "CLOSED FIST: FOLLOW"
                    color = (0, 255, 255)

                    cv2.circle(
                        simulation,
                        tuple(target_position.astype(int)),
                        14,
                        color,
                        2,
                    )
                elif gesture_name == "Open_Palm":
                    status = "OPEN PALM: NORMAL FLOCK"
                    color = (0, 255, 0)
                else:
                    status = gesture_name
                    color = (200, 200, 200)

                cv2.putText(
                    simulation,
                    status,
                    (20, 35),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.8,
                    color,
                    2,
                )

                # Record the simulation only.
                # video.write(simulation)

                # Display both windows.
                cv2.imshow("Boids Simulation", simulation)
                cv2.imshow("Hand Controller", camera_frame)

                key = cv2.waitKey(1) & 0xFF

                if key == ord("q"):
                    break

    finally:
        # video.release()
        camera.release()
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
