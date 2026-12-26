# Oxygen Materials

What should a button do when you press it just inside the left edge?
In this experiment the left side gives way more than the right. Move the
pointer to the other end and the response reverses. Release it and watch
the outline, label and shadow settle at different speeds.

This is a Qt Quick playground for exploring that response and the way
light, texture and depth work together in an Oxygen interface. Three live
panels share one frameless window. A fourth panel uses a reference
image so you can compare the live rendering with
the artwork. Running the scene leaves your desktop style unchanged.

[![The pearl panel and its translucent task list beside the dark and light panels, with the reference artwork behind them](screenshots/overview.png)](screenshots/overview.png)

## The pearl panel and task list

The pearl panel has a full-height [task list](TaskList.qml) in its blurred
cutout. Hover over a label and it shifts inward by 3 px. A faint patch
of light or shade behind the text keeps it legible against the blur.
The selection stays put until you click or use the arrow keys.

One [CollapseButton](qq2Styling/CollapseButton.qml) slides behind the
labels. It takes 100 ms to move one row and 230 ms to travel from the
first task to the last. It goes a little past the target, then settles
back. Click again mid-slide and the button changes course from wherever
it is. Press near either end of the selected row to see it bend.

| Hover over “Walk the dog” | Press the left edge of “Finish project report” |
| --- | --- |
| [![A faint highlight follows the indented label while the second task stays selected](screenshots/task-hover.png)](screenshots/task-hover.png) | [![The left end of the selected button dips inward and glows purple](screenshots/task-press.png)](screenshots/task-press.png) |

The [pearl surface](MotherOfPearl.qml) also reacts to movement. Dragging
the panel brings out more purple and lime glints while the fine grain
stays steady. The glints keep their slow rhythm even during a fast drag.

These close-ups show the same patch of pearl with **Texture Opacity** at
14%. Open them at full size to see the individual glints.

| Pointer outside the panel | Pointer over the pearl | Dragging the panel |
| --- | --- | --- |
| [![Soft bands of colour with a few scattered glints](screenshots/pearl-rest.png)](screenshots/pearl-rest.png) | [![The pointer brings out pale green and pink reflections](screenshots/pearl-light.png)](screenshots/pearl-light.png) | [![More purple and lime specks catch the light as the panel moves](screenshots/pearl-drag.png)](screenshots/pearl-drag.png) |

I’m not quite sold on the mother-of-pearl finish yet, and I’m still
playing with how the list rows look together.

## Authorship

**Nuno Pinheiro** designed and developed Oxygen Materials. He wrote the
[mother-of-pearl fragment shader](motherofpearl.frag) with some help from AI.

## Run the scene

Use Qt 6 with Qt Quick, Controls, Shapes and Effects. The scene was tested
with Qt 6.12. Use a graphics backend that supports shader effects to see
the masked blur and shadows. The software renderer omits those effects.

The bundled pearl shader includes variants for GLSL 1.20 and GLSL ES 1.00.
Both use floating-point `mod()` to place the glints. On OpenGL 2.x the
pearl layer uses an 8-bit texture to avoid requesting an unsupported
floating-point format.

Open [oxygen-materials.qmlproject](oxygen-materials.qmlproject) in Qt Creator, select a desktop
Qt 6 kit and run [oxygen-materials.qml](oxygen-materials.qml). Alternatively, from this directory
use the QML runtime in your Qt 6 installation.

```sh
qml oxygen-materials.qml
```

If `qml` reports that a library import requires a version, check
`qml --version`. On systems where that command selects Qt 5, use the Qt 6
executable directly, for example `/usr/lib/qt6/bin/qml oxygen-materials.qml`.

The scene opens at 1920 × 1080. Use the desktop's close-window shortcut
(usually Alt+F4) to exit. The three small buttons on each panel are visual
samples. There is no installation step or dependency on the Oxygen-Labs
CMake build.

## Screenshots

The red outline exaggerates the movement of the button face. Follow the
crosses along the top and bottom edges to see how the pressed side narrows.

| Press near the left edge | At rest | Press near the right edge |
| --- | --- | --- |
| [![Left end of the outline squeezed inward](screenshots/press-left.png)](screenshots/press-left.png) | [![Rounded outline with straight top and bottom edges](screenshots/rest.png)](screenshots/rest.png) | [![Right end of the outline squeezed inward](screenshots/press-right.png)](screenshots/press-right.png) |

Click **Collapse** to open the cutout. The sharp lower edge of the dark
reference window becomes a soft transition to the blue wallpaper inside
the opening.

[![Expanded cutout showing the blurred edge of the reference window](screenshots/cutout.png)](screenshots/cutout.png)

## Things to try

1. **Press the red outline on the light panel.** Compare a press in the
   middle with one near each end. The crosses show the ten points used by
   this exaggerated demonstration of the button geometry.
2. **Press and hold a labelled button.** Watch how the shadow contracts
   and the label moves. Release the button to see the elastic rebound.
3. **Click Collapse on the light panel.** The bottom-left cutout grows
   from 40 × 40 to 400 × 250. Its width settles before its height.
   Click Restore to reverse the animation.
4. **Drag a panel across the reference artwork.** Look through the cutout
   while changing Blur Opacity. Try resizing the cutout using its top or
   right edge after trying the animation.
5. **Select a task, then click several rows away.** Compare the longer
   slide with a single step up or down using the arrow keys.
6. **Move the pointer across the pearl surface.** Watch how the colours
   shift around it, then drag the panel and let the shimmer settle.
7. **Overlap two live panels.** Press the exposed part of the lower panel
   to bring it forward. Its cutout now shows the panel behind it.

| Control | What changes |
| --- | --- |
| Corner Radius | The curvature of the panels, cutouts and buttons |
| Texture Opacity | The amount of surface grain, from 0 to 20% |
| Scale | The magnification of the scene elements, from 1× to 4× |
| Blur Opacity | The balance between the solid surface and the blurred background |
| Global Volume | The contrast between light and dark stops in the button gradients |

## Known limitations

- Both Collapse buttons control the light panel. Each keeps its own label
  state, so the two labels can disagree.
- Resizing the cutout manually can leave the dragged dimension fixed
  during subsequent animations. Reopen the scene to reset it.
- At higher scales the resize handles can move faster than the pointer
  and the sampled background can drift out of alignment.
- Crazy and Sane change their captions. They do not switch animation modes.

The [code walkthrough](HOW_IT_WORKS.md) explains how the shapes, animation
and masking fit together. The project follows
the [Oxygen-Labs licensing terms](../../README.md#licensing).

## Documentation credit

The Oxygen Materials Markdown documentation was generated with AI.
