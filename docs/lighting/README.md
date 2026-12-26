# Cathedral lighting comparison

[Chosen approach and asset rules](../technical.md#lighting-approach) | [Moving clip](nave.mp4)

Both sheets use the same six cameras before and after the change, with work lights on and in an outage. The stone colour is a neutral test tint of linear 0.45, 0.42, 0.37 at roughness 0.82. The game keeps its greybox colours. Red figures are stationary walkers. The [clip](nave.mp4) shows the camera move at 1280 x 828 and 24 frames per second, first with a power cut on the way, then the nave again in the outage.

![West doors at 0.5 m, west doors on approach and west stair](west.jpg)

![Nave, gallery and breaker](nave.jpg)

Exposure is fixed and the same in every picture. Each view settled for at least 20 frames before capture.

![Side rooms with power on and in an outage](sides.jpg)

The side rooms are the vestry, the organ loft, the upper west stair and the east stair, with the chosen lighting only. The jagged shape on the west stair wall is the shadow of the blocky test walker. The east stair has no walker and no such shape.

## Cameras

| View | Eye in cm | Pitch, yaw in degrees |
| --- | --- | --- |
| Board at 0.5 m | 53, -110, 133 | 0, 180 |
| West doors on approach | 225, 0, 138 | -8, 180 |
| Gallery | 1797.6, 660, 663 | -15, 215 |
| West stair | 138, 380, 160 | 15, 180 |
| Nave toward the breaker | 275, -60, 160 | 4, 14 |
| Breaker | 1500, 720, 160 | -3, 0 |

The horizontal field of view is 90 degrees. The timed camera move lasts 12 s after a 2 s hold. It turns from the west doors, walks the nave, returns along the south aisle, then pans down the gallery.

## Running it again

Copy [LightingProof.cpp](../../Art/Light/LightingProof.cpp) into `Source/Zomb/Private` and add `"RHI"` to the module list in `Source/Zomb/Zomb.Build.cs`. Build ZombEditor and start the project with these flags. Remove both changes afterwards.

```text
-game -unattended -nosound -RenderOffscreen -ResX=2880 -ResY=1864 -ForceRes -NoVSync -LightPlan=<file>
-ExecCmds="t.MaxFPS 0,Automation RunTests Zomb.Lighting.Proof; Quit"
```

The plan file holds one command per line. This one takes two pictures and times both power states at 60% scale.

```text
wait 90
stone
walker 1250 60 0 180
walker -160 -40 0 0
walker -430 380 208 0
power 1
view nave 40 nave_on
power 0
view nave 40 nave_off
exec r.ScreenPercentage 60
power 1
bench on
power 0
bench off
```

`exec` runs any console command, `set <group> <property> <value>` changes a group of lamps, `cost <name>` times the current view and `clip <name> <fps> <start> <end>` saves frames along the camera move. Results go to the log as `Lighting bench` lines and pictures go to `Saved/Screenshots`.
