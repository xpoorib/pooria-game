# Input names

`use Input.` gives every key, mouse button, game-pad button/stick direction
and touch a name, with a value from `0.0` (up) to `1.0` (fully pressed).
`Input.down(name)`, `Input.pressed(name)` (went down this frame) and
`Input.released(name)` (went up this frame) work with physical names and with
game-specific action names (see *Actions* below). Unknown names raise an
`input` error instead of silently reading as up. A key tapped and released
between two frames still counts as pressed for one frame.

## Keyboard

Letters are single lowercase names: `"a"` … `"z"`. Digits: `"0"` … `"9"`.

| Name | Key | Name | Key |
| --- | --- | --- | --- |
| `"up"`, `"down"`, `"left"`, `"right"` | arrow keys | `"page_up"`, `"page_down"` | Page Up / Page Down |
| `"space"` | Space | `"home"`, `"end"` | Home / End |
| `"enter"` | Enter | `"insert"`, `"delete"` | Insert / Delete |
| `"escape"` | Escape | `"backspace"` | Backspace |
| `"tab"` | Tab | `"f1"` … `"f12"` | F1 … F12 |
| `"left_shift"`, `"right_shift"`, `"shift"` | Shift keys (`"shift"` = either) | `"left_ctrl"`, `"right_ctrl"`, `"ctrl"` | Control keys |
| `"left_alt"`, `"right_alt"`, `"alt"` | Alt keys | `"menu"` | Menu key |
| `"comma"`, `"period"`, `"slash"`, `"backslash"` | punctuation | `"kp_0"` … `"kp_9"`, `"kp_enter"`, `"kp_add"`, `"kp_subtract"`, `"kp_multiply"`, `"kp_divide"`, `"kp_decimal"` | keypad |
| `"semicolon"`, `"quote"`, `"minus"`, `"equal"`, `"left_bracket"`, `"right_bracket"`, `"grave"` | punctuation | `"back"` | Android back button |

`Input.down("shift")` (and `"ctrl"`/`"alt"`) is true when either side is
pressed.

## Mouse and touch

| Name | Meaning |
| --- | --- |
| `"mouse_left"`, `"mouse_right"`, `"mouse_middle"`, `"mouse_side"`, `"mouse_extra"` | mouse buttons |
| `"wheel_up"`, `"wheel_down"` | wheel moved this frame (direction only; use `Input.wheel()` for the amount) |
| `"touch"` | any finger touching (the left mouse button counts as a finger on devices without a touch screen) |

Positions are in logical game units (the size you opened the window with):
`Input.mouse_x()`, `Input.mouse_y()`, per-frame motion `Input.mouse_dx()` /
`Input.mouse_dy()`, and current touches via `Input.touch_count()`,
`Input.touch_x(i)`, `Input.touch_y(i)`, `Input.touch_id(i)`.

`Input.typed()` returns the text typed this frame (for text fields);
`Input.last_pressed()` returns the name of the last input that went down
(consuming it), or `""`; `Input.repeated(name)` is true on the initial press
and on key-repeat events.

## Game pads

Four pads are read; player numbers are 1–4 in the `pad_*` functions and the
merged names below always use the first pad that provides the input.

- Buttons: `"pad_a"`, `"pad_b"`, `"pad_x"`, `"pad_y"`, `"pad_up"`, `"pad_down"`,
  `"pad_left"`, `"pad_right"`, `"pad_lb"`, `"pad_rb"`, `"pad_select"`,
  `"pad_start"`, `"pad_guide"`, `"pad_ls"`, `"pad_rs"`.
- Triggers: `"pad_lt"`, `"pad_rt"` (value 0–1, resting triggers read 0).
- Sticks: `"stick_left"`, `"stick_right"`, `"stick_up"`, `"stick_down"` and
  `"rstick_left"`, `"rstick_right"`, `"rstick_up"`, `"rstick_down"` (strength
  after the deadzone).

`Input.deadzone(amount)` sets the stick deadzone (default `0.2`, clamped to
`0.01`–`0.9`). `Input.pad_connected(player)`, `Input.pad_name(player)`,
`Input.pad_value(player, name)` and `Input.pad_pressed(player, name)` read a
specific pad.

## Actions

Actions give your own names to any number of physical inputs. An action's
value is the maximum of its bindings, so `down`/`pressed`/`released`/`value`
work exactly as for physical names:

```pooria
Input.bind("jump", "space").
Input.bind("jump", "pad_a").
Input.bind_all("move_left", ["left", "a", "stick_left"]).

if Input.pressed("jump") then
  ...
end
let direction be Input.axis("move_left", "move_right").
```

`Input.axis(negative, positive)` returns `value(positive) - value(negative)`
in `[-1, 1]`. `Input.bindings(action)` lists an action's physical names,
`Input.is_bound(action)` says whether a name is an action, and
`Input.unbind(action)` removes all of its bindings (the action then reads 0).
Up to 12 bindings per action and 256 actions are stored; action names win
over physical names if they collide.

## On-screen controls and simulation

`Input.virtual_set(name, amount)` feeds a value into a physical input from an
on-screen control; it takes effect in the same frame. `Input.simulate(name,
amount)`, `Input.simulate_mouse(x, y)` and `Input.simulate_touch(id, x, y,
on)` inject input for automated tests; simulated values take effect from the
next frame poll. The `POORIA_GAME_INPUT` environment variable scripts the same
events by frame number — see [testing.md](testing.md).
