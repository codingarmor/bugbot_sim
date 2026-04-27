import math
import sys

import pygame

from world import default_world
from robot import Robot, scan
from controller import reactive_control


WIDTH, HEIGHT = 800, 600
FPS = 60
THETA_DEG = 15.0
SENSOR_RANGE = 200.0
SENSOR_NOISE_STD = 3.0


def draw(screen, walls, robot, readings, font):
    screen.fill((20, 20, 28))

    for w in walls:
        pygame.draw.line(screen, (210, 210, 230), (w.x1, w.y1), (w.x2, w.y2), 2)

    for abs_angle, _rel, d in readings:
        ex = robot.x + math.cos(abs_angle) * d
        ey = robot.y + math.sin(abs_angle) * d
        pygame.draw.line(screen, (70, 110, 80), (robot.x, robot.y), (ex, ey), 1)
        pygame.draw.circle(screen, (220, 220, 90), (int(ex), int(ey)), 2)

    pygame.draw.circle(screen, (90, 180, 255),
                       (int(robot.x), int(robot.y)), int(robot.radius))
    hx = robot.x + math.cos(robot.heading) * robot.radius * 1.6
    hy = robot.y + math.sin(robot.heading) * robot.radius * 1.6
    pygame.draw.line(screen, (255, 255, 255),
                     (robot.x, robot.y), (hx, hy), 2)

    info = (f"theta={THETA_DEG:.0f} deg  rays={len(readings)}  "
            f"range={SENSOR_RANGE:.0f}  noise std={SENSOR_NOISE_STD:.1f}  "
            f"[ESC quit, R reset]")
    surf = font.render(info, True, (200, 200, 220))
    screen.blit(surf, (8, 8))


def make_robot():
    return Robot(80, 80, heading=0.3)


def main():
    pygame.init()
    screen = pygame.display.set_mode((WIDTH, HEIGHT))
    pygame.display.set_caption("BugBot Sim")
    clock = pygame.time.Clock()
    font = pygame.font.SysFont("menlo,monaco,consolas,monospace", 14)

    walls = default_world(WIDTH, HEIGHT)
    robot = make_robot()

    running = True
    while running:
        dt = clock.tick(FPS) / 1000.0
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    running = False
                elif event.key == pygame.K_r:
                    robot = make_robot()

        readings = scan(robot, walls,
                        theta_deg=THETA_DEG,
                        max_range=SENSOR_RANGE,
                        noise_std=SENSOR_NOISE_STD)
        reactive_control(robot, readings)
        robot.step(dt)

        robot.x = max(robot.radius, min(WIDTH - robot.radius, robot.x))
        robot.y = max(robot.radius, min(HEIGHT - robot.radius, robot.y))

        draw(screen, walls, robot, readings, font)
        pygame.display.flip()

    pygame.quit()
    return 0


if __name__ == "__main__":
    sys.exit(main())
