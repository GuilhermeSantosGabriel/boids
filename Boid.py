import random
import numpy as np


class Boid:

    def __init__(self):
        self.position = np.array([0.0, 0.0])
        self.velocity = np.array([0.0, 0.0])


class Flock:

    def __init__(self, boids: list[Boid]):
        self.boids = boids
        self.boid_max_speed = 2
        self.neighbourhood_radius = 100
        self.neighbourhood_angle = 180
        self.steer_towards_center_factor = 0.05
        self.personal_space_distance = 20

    def randomize_positions(self, width: int, height: int):
        for boid in self.boids:
            boid.position = np.array([
                random.uniform(0, width),
                random.uniform(0, height)
            ])

            angle = random.uniform(0, 2 * np.pi)
            speed = random.uniform(0, self.boid_max_speed)

            boid.velocity = np.array([
                np.cos(angle) * speed,
                np.sin(angle) * speed
            ])

    def limit_speed(self, boid: Boid):
        speed = np.linalg.norm(boid.velocity)

        if speed > self.boid_max_speed:
            boid.velocity = (
                boid.velocity / speed
            ) * self.boid_max_speed

    def get_neighbours(self, boid: Boid):
        neighbours = []

        # CHANGED
        # The orientation now comes from the velocity vector.
        half_neighbourhood_angle = self.neighbourhood_angle / 2

        for other_boid in self.boids:

            if other_boid is boid:
                continue

            distance = np.linalg.norm(
                other_boid.position - boid.position
            )

            if distance < self.neighbourhood_radius:

                direction = other_boid.position - boid.position

                boid_orientation = np.degrees(
                    np.arctan2(
                        boid.velocity[1],
                        boid.velocity[0]
                    )
                )

                angle = np.degrees(
                    np.arctan2(
                        direction[1],
                        direction[0]
                    )
                )

                angle_difference = (
                    angle - boid_orientation + 180
                ) % 360 - 180

                if abs(angle_difference) <= half_neighbourhood_angle:
                    neighbours.append(other_boid)

        return neighbours  # CHANGED

    def separation_rule(
        self,
        boid: Boid,
        neighbours: list[Boid]
    ):

        separation_vector = np.array([0.0, 0.0])  # CHANGED

        for other_boid in neighbours:

            distance = np.linalg.norm(
                other_boid.position - boid.position
            )

            if distance < self.personal_space_distance:
                separation_vector -= (
                    other_boid.position - boid.position
                )

        return separation_vector * self.personal_space_distance * 0.1

    def alignment_rule(
        self,
        boid: Boid,
        neighbours: list[Boid]
    ):

        if len(neighbours) == 0:
            return np.array([0.0, 0.0])

        average_velocity = np.add.reduce(
            [other_boid.velocity for other_boid in neighbours]
        ) / len(neighbours)

        return average_velocity - boid.velocity

    def cohesion_rule(
        self,
        boid: Boid,
        neighbours: list[Boid]
    ):

        if len(neighbours) == 0:
            return np.array([0.0, 0.0])

        center_of_mass = np.add.reduce(
            [other_boid.position for other_boid in neighbours]
        ) / len(neighbours)

        return (
            center_of_mass - boid.position
        ) * self.steer_towards_center_factor

    def update_boid(self, boid):

        neighbourhood = self.get_neighbours(boid)

        separation = self.separation_rule(
            boid,
            neighbourhood
        )

        alignment = self.alignment_rule(
            boid,
            neighbourhood
        )

        cohesion = self.cohesion_rule(
            boid,
            neighbourhood
        )

        boid.velocity += (
            separation
            + alignment
            + cohesion
        )

        self.limit_speed(boid)

        boid.position += boid.velocity