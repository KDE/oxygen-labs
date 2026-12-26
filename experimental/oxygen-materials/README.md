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

[![Dark and light Oxygen panels beside the five style sliders, with a reference window behind the light panel](screenshots/overview.png)](screenshots/overview.png)

## Authorship

**Nuno Pinheiro** designed and developed Oxygen Materials. He wrote the
[mother-of-pearl fragment shader](motherofpearl.frag) with some help from AI.

## Run the scene

Use Qt 6 with Qt Quick, Controls, Shapes and Effects. The scene was tested
with Qt 6.12. Use a graphics backend that supports shader effects to see
the masked blur and shadows. The software renderer omits those effects.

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
5. **Move the upper light panel.** Drag it faster to reveal more grain.
   Hold the pointer over the pearl surface to bring out purple and lime
   glints. Move the pointer away to see the quieter shimmer.
6. **Overlap two live panels.** Press the exposed part of the lower panel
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
