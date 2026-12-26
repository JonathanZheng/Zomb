"""Centimetres, indexed from the bottom left of the room face."""
from random import Random

RISES = [[25, 37, 38, 42, 42, 46], [38, 36, 42, 39, 40, 35],
         [31, 32, 36, 31, 34, 30, 36], [41, 39, 36, 38, 41, 35],
         [34, 31, 31, 36, 33, 34, 31], [39, 41, 37, 36, 35, 42]]
HEADS = [[105, 255, 353, 466, 572], [23, 133, 285, 412, 499],
         [96, 196, 296, 395, 484], [41, 180, 313, 462],
         [115, 212, 330, 423, 516], [104, 181, 290, 433, 507]]


def blocks(lift, bay):
    rng = Random(230 * lift + bay)
    z = 0
    for row, rise in enumerate(RISES[lift]):
        # Stagger the module boundary itself above the piers.
        def joint(i):
            if lift < 3 or i in (0, 4):
                return 600 * i
            return 600 * i + Random(900 * lift + 20 * row + i).randint(-56, 56)

        left, right = joint(bay), joint(bay + 1)
        heads = [left]
        if not bay and not lift:
            heads.extend(HEADS[row])
        else:
            while right - heads[-1] > 156:
                heads.append(heads[-1] + rng.randint(68, min(140, right - heads[-1] - 53)))
        heads.append(right)
        for col, (a, b) in enumerate(zip(heads, heads[1:])):
            yield (lift, bay, row, col), a, b, z + lift * 230, z + rise + lift * 230
        z += rise
        assert z <= 230
    assert z == 230
