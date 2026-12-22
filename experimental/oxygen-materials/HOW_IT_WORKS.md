# How Oxygen Materials works

Start in [oxygen-materials.qml](oxygen-materials.qml). The easiest way to follow the experiment
is to trace two events through the scene. The first is a press on a
button. The second is moving a cutout across the wallpaper.

## From a press to a curved button

[CollapseButton.qml](qq2Styling/CollapseButton.qml) uses a Qt Quick
Controls `Button`. Qt supplies the input state, including `down`,
`hovered` and `pressX`. The component supplies its own background and
label. Several layers react to the same press.

Compare the shadow under **Collapse** with the shadow under **Sane**.
At 2.5× scale you can see the gap close under the left side of the
pressed button while the button below stays raised.

| At rest | Holding down the left side of Collapse |
| --- | --- |
| [![Raised Collapse and Sane buttons with soft shadows](screenshots/raised.png)](screenshots/raised.png) | [![Collapse bends down on the left and casts a shorter shadow](screenshots/pressed.png)](screenshots/pressed.png) |

| Layer | Response |
| --- | --- |
| Shadow | A blurred copy changes its margins, vertical offset and blur on press. |
| Hover light | A moving radial mask reveals parts of a blurred glow. The mask animation pauses while pressed. |
| Rim and face | Two gradient-filled paths move down together by two pixels. The inner path leaves a narrow rim visible. |
| Label | Two text items draw the outline and foreground. The label moves on a separate timer. |

[ButtonShape.qml](qq2Styling/ButtonShape.qml) constructs the rim, face
and shadow. It defines ten points around the outline. Two curves meet
near the press on each long edge. Arcs form the corners and straight
segments join the sides. The horizontal position is clamped so the
curves have space near the corners.

The left and right displacements use squared distance weights. If
`u` is the clamped press position divided by the width and `d` is the
deformation setting, the left displacement is `1.4 × d × (1 − u)²`
and the right displacement is `1.4 × d × u²`. A press a quarter of
the way across the face gives the left side nine times the displacement
of the right. At the centre the two sides move equally.

The body moves over 150 ms and the label over 190 ms. The corner
displacements animate over 1,250 ms and the central displacement over
1,300 ms with elastic easing. That difference makes the surface keep
moving briefly after the label has settled.

[ButtonShapeGlow.qml](qq2Styling/ButtonShapeGlow.qml) draws a related
path for the glow. It uses a fixed purple fill. The red `tenPointObject`
in [oxygen-materials.qml](oxygen-materials.qml) has its own deformation equations and larger
offsets so you can [compare left and right presses](README.md#screenshots).

## From the wallpaper to a blurred cutout

The capture boundary is important. The `sceneContent` item contains the
wallpaper and a resizable nine-slice [reference window](images/darkWindow.png).
The live panels are siblings of that branch. When two live panels overlap,
the cutout still samples the wallpaper and the reference window. It does
not capture the other live panel or itself.

[WindowRect.qml](WindowRect.qml) draws each panel using two shadow
sources, a gradient outline, a rounded surface and a masked highlight.
The dark panel uses [texture.png](images/texture.png) and the light one
uses [texture2.png](images/texture2.png). The image tiles are drawn at
quarter scale. The surface mask keeps the highlight and texture inside
the rounded edge.

[Holle.qml](Holle.qml) creates the apparent opening in the lower-left
corner. The name follows the spelling used in the code.

1. `mirrorSource` maps its origin into `sceneContent`. It extends 60
   units past the cutout on all sides and samples the central two thirds
   of this padded rectangle. Stretching that sample gives a magnified view.
2. A `MultiEffect` blurs the capture and adjusts brightness. The light
   and dark panels use different brightness values.
3. [RoundedRectShape.qml](RoundedRectShape.qml) draws the boundary with
   arcs that turn outwards where the cutout joins the panel edges. The
   same geometry supplies the outline, shadow and mask.
4. [OpacityMaskBlue.qml](OpacityMaskBlue.qml) runs the compiled fragment
   shader. A separate masked pass draws the blurred inset shadow.

The [fragment shader](opacitymask.frag) computes
`a = source alpha × mask alpha × (1 − mask blue)`. Opaque yellow has
zero blue and passes the source through. Full blue suppresses it.
Transparent parts of the mask suppress it too. The final output is
multiplied by Qt's item opacity.

## Movement, resizing and animation

[DragResizable.qml](DragResizable.qml) handles centre dragging, four
edges and the bottom-right corner. Pressing the centre raises the target
above its siblings. Each panel also has a second instance for the cutout.
This instance accepts only the top and right edges because the lower-left
corner stays anchored to the panel.

The light panel binds the cutout dimensions to `holleWidth` and
`holleHeight`, limited by the available panel space. The buttons change
those properties. The elastic behaviours run for 3 seconds horizontally
and 4.3 seconds vertically. The resize handlers assign directly to the
cutout's width or height. That assignment removes the corresponding QML
binding, which explains why a subsequent button press can animate only
one dimension.

## Project and shader files

[oxygen-materials.qmlproject](oxygen-materials.qmlproject) selects the entry point for Qt Creator.
Running from disk resolves the QML components, images and shader relative
to the source files. [oxygen-materials.qrc](oxygen-materials.qrc) lists the QML and artwork but
omits the shader package. A resource-only build needs to include
`opacitymask.frag.qsb` alongside `OpacityMaskBlue.qml`.

After changing the shader, rebuild it with the Qt 6 Shader Tools utility
from this directory.

```sh
qsb --qt6 -o opacitymask.frag.qsb opacitymask.frag
```

The [included shader package](opacitymask.frag.qsb) lets you run the
scene without doing this step.
