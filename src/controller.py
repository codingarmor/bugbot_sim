import math


def _wrap(angle: float) -> float:
    return ((angle + math.pi) % (2.0 * math.pi)) - math.pi


def reactive_control(robot, readings, safe_dist: float = 70.0,
                     cruise_speed: float = 80.0, slow_speed: float = 25.0):
    front = [d for _, rel, d in readings if abs(_wrap(rel)) < math.radians(25)]
    front_clear = min(front) if front else 0.0

    if front_clear > safe_dist:
        robot.linear_speed = cruise_speed
        robot.angular_speed *= 0.6
        return

    best_rel = None
    best_d = -1.0
    for _, rel, d in readings:
        rel_n = _wrap(rel)
        if abs(rel_n) > math.pi / 2.0:
            continue
        if d > best_d:
            best_d = d
            best_rel = rel_n

    if best_rel is None or best_d < safe_dist * 0.6:
        robot.linear_speed = 0.0
        robot.angular_speed = robot.max_angular
        return

    sign = 1.0 if best_rel >= 0 else -1.0
    robot.linear_speed = slow_speed
    robot.angular_speed = sign * robot.max_angular
