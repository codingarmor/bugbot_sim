import os
import sys

os.environ.setdefault("SDL_VIDEODRIVER", "dummy")

import pygame

from world import default_world
from robot import Robot, scan
from controller import reactive_control
from main import draw, WIDTH, HEIGHT, THETA_DEG, SENSOR_RANGE, SENSOR_NOISE_STD


def main(out_path: str = "screenshot.png", warmup_seconds: float = 6.0,
         dt: float = 1.0 / 60.0):
    pygame.init()
    screen = pygame.display.set_mode((WIDTH, HEIGHT))
    font = pygame.font.SysFont("menlo,monaco,consolas,monospace", 14)

    walls = default_world(WIDTH, HEIGHT)
    robot = Robot(80, 80, heading=0.3)

    steps = int(warmup_seconds / dt)
    readings = []
    for _ in range(steps):
        readings = scan(robot, walls,
                        theta_deg=THETA_DEG,
                        max_range=SENSOR_RANGE,
                        noise_std=SENSOR_NOISE_STD)
        reactive_control(robot, readings)
        robot.step(dt)
        robot.x = max(robot.radius, min(WIDTH - robot.radius, robot.x))
        robot.y = max(robot.radius, min(HEIGHT - robot.radius, robot.y))

    draw(screen, walls, robot, readings, font)
    pygame.image.save(screen, out_path)
    pygame.quit()
    print(f"saved {out_path}")
    return 0


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "screenshot.png"
    sys.exit(main(out))
