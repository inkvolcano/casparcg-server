# Item transforms

Normally, mixer settings such as `MIXER 1-10 FILL` belong to the layer. They stay behind for the next item, and during a
transition the outgoing and incoming pictures share them.

An item can instead bring its own:

    PLAY 1-10 AMB MIX 25 TRANSFORM "FILL 0.1 0.1 0.5 0.5|OPACITY 0.8"

These come and go with the item. During a transition, both items keep their own.

## Commands

`TRANSFORM` works with `LOADBG`, `LOAD` and `PLAY`, anywhere after the clip name, and at the end of `CG ADD`.

The value is a list of mixer commands, separated by `|`. Each is written as for `MIXER`, without the channel and layer,
including the optional duration and tween:

    LOADBG 1-10 AMB AUTO TRANSFORM "FILL 0 0 0.5 0.5 25 EASEINSINE"

- Allowed: `KEYER`, `INVERT`, `CHROMA`, `BLEND`, `OPACITY`, `BRIGHTNESS`, `SATURATION`, `CONTRAST`, `LEVELS`, `FILL`,
  `CLIP`, `ANCHOR`, `CROP`, `ROTATION`, `PERSPECTIVE` and `VOLUME`.
- `TRANSFORM CLEAR` is for an item which has nothing changed, but should not use the settings of the layer.
- As with `MIXER`, the last command decides the duration and tween of all that were started together.
- The commands apply in order, so `OPACITY 0|OPACITY 1 25` fades in from nothing.
- An animation starts when the item starts to play, also when it was loaded much earlier with `LOADBG`. After `LOAD`, the
  item shows the start of the animation until `PLAY`.
- An invalid value gives `403`, or `402` when numbers are missing. Nothing is loaded in that case.

`INFO FEATURES` replies with `201 INFO FEATURES OK` and the line `ITEM_TRANSFORM`. Servers without this feature reply with
`200 INFO OK` and their channels, and ignore `TRANSFORM`.

## How it works with the other commands

- `MIXER` changes both the item on air and the layer. The change to the item goes away together with the item. The one to
  the layer is only seen on items which were loaded without `TRANSFORM`, for which nothing is different from before.
- `MIXER` queries reply with the values of the item on air, if it has its own.
- `MIXER CLEAR` clears both.
- `SWAP` always moves the transform of an item together with the item. `TRANSFORMS` is for those of the layer.
- `PUSH`, `SLIDE`, `WIPE` and the mask of a `STING` move within the area of each item, as they did within that of the
  layer. The overlay of a `STING` follows the incoming item.
- During a transition between items with different blend modes, each is blended separately. A layer with `KEYER` below
  them does not affect them until the transition is over.
