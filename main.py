from Boid import Boid, Flock
import numpy as np
import cv2

width, height = 1920, 1080
fps = 30

boids = [Boid() for _ in range(600)]

flock = Flock(boids)

flock.randomize_positions(width, height)
flock.randomize_colors()

# Video writer
fourcc = cv2.VideoWriter_fourcc(*"mp4v")
video = cv2.VideoWriter(
    "boids_simulation.mp4",
    fourcc,
    fps,
    (width, height)
)

while True:
    frame = np.zeros((height, width, 3), dtype=np.uint8)

    for boid in flock.boids:
        flock.update_boid(boid)

    for boid in flock.boids:
        cv2.circle(
            frame,
            (int(boid.position[0]), int(boid.position[1])),
            3,
            boid.color,
            -1
        )

    # Write frame to video
    video.write(frame)

    cv2.imshow("Boids Simulation", frame)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# Release resources
video.release()
cv2.destroyAllWindows()