import math
import random


class Robot:
    def __init__(self, x: float, y: float, heading: float = 0.0, radius: float = 12.0):
        self.x = x
        self.y = y
        self.heading = heading
        self.radius = radius
        self.linear_speed = 80.0
        self.angular_speed = 0.0
        self.max_angular = 2.5

    def step(self, dt: float):
        self.heading += self.angular_speed * dt
        self.x += math.cos(self.heading) * self.linear_speed * dt
        self.y += math.sin(self.heading) * self.linear_speed * dt


def _ray_segment_intersect(ox, oy, dx, dy, x1, y1, x2, y2):
    sx = x2 - x1
    sy = y2 - y1
    denom = dx * sy - dy * sx
    if abs(denom) < 1e-9:
        return None
    t = ((x1 - ox) * sy - (y1 - oy) * sx) / denom
    u = ((x1 - ox) * dy - (y1 - oy) * dx) / denom
    if t >= 0 and 0.0 <= u <= 1.0:
        return t
    return None


def _cast_ray(ox, oy, angle, walls, max_range):
    dx = math.cos(angle)
    dy = math.sin(angle)
    best = max_range
    for w in walls:
        t = _ray_segment_intersect(ox, oy, dx, dy, w.x1, w.y1, w.x2, w.y2)
        if t is not None and t < best:
            best = t
    return best


def scan(robot: Robot, walls, theta_deg: float = 15.0, max_range: float = 200.0,
         noise_std: float = 3.0):
    readings = []
    n_rays = max(1, int(round(360.0 / theta_deg)))
    for i in range(n_rays):
        rel = math.radians(i * theta_deg)
        abs_angle = robot.heading + rel
        d_true = _cast_ray(robot.x, robot.y, abs_angle, walls, max_range)
        d_noisy = max(0.0, min(max_range, d_true + random.gauss(0.0, noise_std)))
        readings.append((abs_angle, rel, d_noisy))
    return readings
