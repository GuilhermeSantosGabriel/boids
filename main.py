from Boid import Boid, Flock
import numpy as np
import cv2

width, height = 1200, 1000

boids = [Boid() for _ in range(100)]

flock = Flock(boids)

flock.randomize_positions(width, height)

while(True):
    frame = np.zeros((height, width, 3), dtype=np.uint8)

    for boid in flock.boids:
        flock.update_boid(boid)

    for boid in flock.boids:
        cv2.circle(
            frame,
            (int(boid.position[0]), int(boid.position[1])),
            3,
            (255, 255, 255),
            -1
        )

    cv2.imshow("Flock Simulation", frame)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break