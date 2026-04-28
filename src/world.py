from dataclasses import dataclass


@dataclass
class Wall:
    x1: float
    y1: float
    x2: float
    y2: float


def default_world(width: int = 800, height: int = 600):
    walls = [
        Wall(0, 0, width, 0),
        Wall(width, 0, width, height),
        Wall(width, height, 0, height),
        Wall(0, height, 0, 0),
        Wall(200, 150, 200, 400),
        Wall(200, 400, 350, 400),
        Wall(500, 100, 500, 300),
        Wall(550, 350, 700, 350),
        Wall(550, 350, 550, 500),
        Wall(350, 250, 430, 250),
    ]
    return walls
