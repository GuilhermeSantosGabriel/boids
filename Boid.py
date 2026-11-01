import random
import numpy as np


class Boid:

    def __init__(self):
        self.position = np.array([0.0, 0.0])
        self.velocity = np.array([0.0, 0.0])
        self.color = (255, 255, 255)


class Flock:

    def __init__(self, boids: list[Boid], border_upper_left: tuple[int, int] = (-20, -20), border_lower_right: tuple[int, int] = (1220, 820)):
        self.boids = boids
        self.boid_max_speed = 10
        self.boid_min_speed = 1
        self.neighbourhood_radius = 60
        self.neighbourhood_angle = 360
        self.steer_towards_center_factor = 0.05
        self.personal_space_distance = 80
        self.separation_factor = 0.6
        self.alightment_factor = 0.1

        self.border_uppper_left = np.array(border_upper_left)
        self.border_lower_right = np.array(border_lower_right)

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

    def randomize_colors(self):
        for boid in self.boids:
            boid.color = (
                random.randint(0, 255),
                random.randint(0, 255),
                random.randint(0, 255)
            )

    def limit_speed(self, boid: Boid):
        speed = np.linalg.norm(boid.velocity)

        if speed > self.boid_max_speed:
            boid.velocity = (
                boid.velocity / speed
            ) * self.boid_max_speed
        if speed < self.boid_min_speed:
            boid.velocity = (
                boid.velocity / speed
            ) * self.boid_min_speed

    def get_neighbours(self, boid: Boid):
        neighbours = []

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

        return neighbours

    def separation_rule(
        self,
        boid: Boid,
        neighbours: list[Boid]
    ):

        separation_vector = np.array([0.0, 0.0])

        for other_boid in neighbours:

            distance = np.linalg.norm(
                other_boid.position - boid.position
            )

            if distance < self.personal_space_distance:
                separation_vector -= (
                    other_boid.position - boid.position
                )/distance

        return separation_vector * self.separation_factor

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

        return (average_velocity - boid.velocity)* self.alightment_factor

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


    def within_bounds_rule(self, boid: Boid):
        bounds_separation_vector = np.array([0.0, 0.0])

        if boid.position[0] < self.border_uppper_left[0] + self.personal_space_distance:
            bounds_separation_vector[0] = self.personal_space_distance
        elif boid.position[0] > self.border_lower_right[0] - self.personal_space_distance:
            bounds_separation_vector[0] = -self.personal_space_distance
        if boid.position[1] < self.border_uppper_left[1] + self.personal_space_distance:
            bounds_separation_vector[1] = self.personal_space_distance
        elif boid.position[1] > self.border_lower_right[1] - self.personal_space_distance:
            bounds_separation_vector[1] = -self.personal_space_distance

        return bounds_separation_vector * self.separation_factor

    def update_boid(self, boid, target_position=None):
        neighbourhood = self.get_neighbours(boid) 
        # neighbourhood = self.boids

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

        within_bounds = self.within_bounds_rule(boid)

        # Normal flocking behavior.
        acceleration = (
            separation
            + alignment
            + cohesion
            + within_bounds
        )

        # Optional attraction toward the hand.
        if target_position is not None:
            direction = target_position - boid.position
            distance = np.linalg.norm(direction)

            if distance > 1e-6:
                follow_strength = 0.8
                acceleration += (
                    direction / distance
                ) * follow_strength

        boid.velocity += acceleration

        self.limit_speed(boid)

        boid.position += boid.velocity
