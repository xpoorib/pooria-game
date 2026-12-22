# UI: panels, labels, buttons, sliders, checkboxes, progress bars, text input,
# dialogs and a virtual joystick. Draw widgets every frame and they report
# clicks and edits; mouse, touch and pads all work through Input.
#
#   let start be UI.make_button(300, 200, 200, 48, "Play").
#   if UI.draw_button(start) then
#     Game.quit().
#   end

use Draw.
use Color.
use Input.
use Game.
use Window.
use Math.
use Strings.
use Collections.

type Button {
  x as Num,
  y as Num,
  width as Num,
  height as Num,
  text as Text,
  color as Int,
  hover_color as Int,
  text_color as Int,
  text_size as Num,
  enabled as Bool,
  hovered as Bool,
  pressed_inside as Bool
}

type Slider {
  x as Num,
  y as Num,
  width as Num,
  height as Num,
  value as Num,
  min_value as Num,
  max_value as Num,
  color as Int,
  track_color as Int,
  knob_color as Int,
  dragging as Bool,
  enabled as Bool
}

type CheckBox {
  x as Num,
  y as Num,
  size as Num,
  text as Text,
  text_size as Num,
  checked as Bool,
  color as Int,
  mark_color as Int,
  text_color as Int,
  enabled as Bool,
  pressed_inside as Bool
}

type TextInput {
  x as Num,
  y as Num,
  width as Num,
  height as Num,
  text_size as Num,
  text as Text,
  placeholder as Text,
  cursor as Int,
  active as Bool,
  blink as Num,
  color as Int,
  border_color as Int,
  text_color as Int
}

let dialog_button be Button {
  x: 0.0, y: 0.0, width: 160.0, height: 40.0, text: "OK",
  color: 0x2D7DFFFF, hover_color: 0x5A9BFFFF, text_color: 0xFFFFFFFF,
  text_size: 18.0, enabled: true, hovered: false, pressed_inside: false
}.
let stick_active be false.
let stick_id be -1.
let stick_x be 0.0.
let stick_y be 0.0.

function pointer_x() as Num
  if Input.touch_count() > 0 then
    return Input.touch_x(0).
  end
  return Input.mouse_x().
end

function pointer_y() as Num
  if Input.touch_count() > 0 then
    return Input.touch_y(0).
  end
  return Input.mouse_y().
end

function pointer_pressed() as Bool
  return Input.pressed("mouse_left") or Input.pressed("touch").
end

function pointer_released() as Bool
  return Input.released("mouse_left") or Input.released("touch").
end

function inside(x as Num, y as Num, width as Num, height as Num) as Bool
  return Input.over(x, y, width, height) or touch_inside(x, y, width, height).
end

function touch_inside(x as Num, y as Num, width as Num, height as Num) as Bool
  for i from 0 to Input.touch_count() - 1 do
    if Input.touch_x(i) >= x and Input.touch_x(i) < x + width and Input.touch_y(i) >= y and Input.touch_y(i) < y + height then
      return true.
    end
  end
  return false.
end

# ---- panels and labels -------------------------------------------------------
function draw_panel(x as Num, y as Num, width as Num, height as Num, color as Int) as Void
  Draw.rect_round(x, y, width, height, 10, color).
end

function draw_panel_border(x as Num, y as Num, width as Num, height as Num, color as Int, border as Int) as Void
  Draw.rect_round(x, y, width, height, 10, color).
  Draw.rect_round_lines(x, y, width, height, 10, 2, border).
end

function draw_label(text as Text, x as Num, y as Num, size as Num, color as Int) as Void
  Draw.text(text, x, y, size, color).
end

function draw_label_center(text as Text, x as Num, y as Num, size as Num, color as Int) as Void
  Draw.text_center(text, x, y, size, color).
end

function draw_label_right(text as Text, x as Num, y as Num, size as Num, color as Int) as Void
  Draw.text_right(text, x, y, size, color).
end

function draw_progress(x as Num, y as Num, width as Num, height as Num, ratio as Num, color as Int, background as Int) as Void
  Draw.rect_round(x, y, width, height, height / 2.0, background).
  let amount be Math.clamp(ratio, 0.0, 1.0) * width.
  if amount > 0.0 then
    Draw.rect_round(x, y, amount, height, height / 2.0, color).
  end
end

function centered_x(width as Num) as Num
  return (Window.width() - width) / 2.0.
end

# ---- buttons -------------------------------------------------------------------
function make_button(x as Num, y as Num, width as Num, height as Num, text as Text) as Button
  return Button {
    x: x, y: y, width: width, height: height, text: text,
    color: Color.BLUE, hover_color: Color.lighten(Color.BLUE, 0.25),
    text_color: Color.WHITE, text_size: 18.0, enabled: true,
    hovered: false, pressed_inside: false
  }.
end

function draw_button(button as Button) as Bool
  set button.hovered to button.enabled and inside(button.x, button.y, button.width, button.height).
  let clicked be false.
  if button.enabled and pointer_pressed() and button.hovered then
    set button.pressed_inside to true.
  end
  if pointer_released() then
    if button.enabled and button.pressed_inside and button.hovered then
      set clicked to true.
    end
    set button.pressed_inside to false.
  end
  let fill be button.color.
  if not button.enabled then
    set fill to Color.fade(button.color, 0.4).
  else if button.pressed_inside then
    set fill to Color.darken(button.color, 0.25).
  else if button.hovered then
    set fill to button.hover_color.
  end
  Draw.rect_round(button.x, button.y, button.width, button.height, 10, fill).
  Draw.text_center(button.text, button.x + button.width / 2.0, button.y + button.height / 2.0, button.text_size, button.text_color).
  return clicked.
end

# ---- sliders ---------------------------------------------------------------------
function make_slider(x as Num, y as Num, width as Num, value as Num, min_value as Num, max_value as Num) as Slider
  return Slider {
    x: x, y: y, width: width, height: 28.0,
    value: value, min_value: min_value, max_value: max_value,
    color: Color.BLUE, track_color: Color.DARK_GRAY, knob_color: Color.WHITE,
    dragging: false, enabled: true
  }.
end

function slider_ratio(slider as Slider) as Num
  if slider.max_value <= slider.min_value then
    return 0.0.
  end
  return Math.clamp((slider.value - slider.min_value) / (slider.max_value - slider.min_value), 0.0, 1.0).
end

function set_slider(slider as Slider, value as Num) as Void
  set slider.value to Math.clamp(value, slider.min_value, slider.max_value).
end

function draw_slider(slider as Slider) as Num
  let middle_y be slider.y + slider.height / 2.0.
  if slider_pressed(slider) then
    set slider.dragging to true.
  end
  if slider.dragging then
    if pointer_released() then
      set slider.dragging to false.
    else
      let ratio be Math.clamp((pointer_x() - slider.x) / slider.width, 0.0, 1.0).
      set slider.value to slider.min_value + ratio * (slider.max_value - slider.min_value).
    end
  end
  Draw.rect_round(slider.x, slider.y + slider.height / 2.0 - 4.0, slider.width, 8, 4, slider.track_color).
  let filled be slider.width * slider_ratio(slider).
  if filled > 0.0 then
    Draw.rect_round(slider.x, middle_y - 4.0, filled, 8, 4, slider.color).
  end
  Draw.circle(slider.x + filled, middle_y, slider.height / 2.0 - 2.0, slider.knob_color).
  Draw.circle_lines(slider.x + filled, middle_y, slider.height / 2.0 - 2.0, 2, Color.fade(slider.knob_color, 0.5)).
  return slider.value.
end

function slider_pressed(slider as Slider) as Bool
  return slider.enabled and pointer_pressed() and inside(slider.x, slider.y, slider.width, slider.height).
end

# ---- check boxes -------------------------------------------------------------------
function make_checkbox(x as Num, y as Num, size as Num, text as Text, checked as Bool) as CheckBox
  return CheckBox {
    x: x, y: y, size: size, text: text, text_size: 18.0, checked: checked,
    color: Color.BLUE, mark_color: Color.WHITE, text_color: Color.WHITE,
    enabled: true, pressed_inside: false
  }.
end

function draw_checkbox(box as CheckBox) as Bool
  let over_box be box.enabled and inside(box.x, box.y, box.size, box.size).
  if over_box and pointer_pressed() then
    set box.pressed_inside to true.
  end
  if pointer_released() then
    if box.enabled and box.pressed_inside and over_box then
      set box.checked to not box.checked.
    end
    set box.pressed_inside to false.
  end
  Draw.rect_round(box.x, box.y, box.size, box.size, 5, box.color).
  if box.checked then
    Draw.polyline([box.x + box.size * 0.2, box.y + box.size * 0.52, box.x + box.size * 0.42, box.y + box.size * 0.75, box.x + box.size * 0.8, box.y + box.size * 0.28], 3, box.mark_color).
  end
  if box.text != "" then
    Draw.text(box.text, box.x + box.size + 10.0, box.y + box.size / 2.0 - box.text_size / 2.0, box.text_size, box.text_color).
  end
  return box.checked.
end

# ---- text input -----------------------------------------------------------------------
function make_text_input(x as Num, y as Num, width as Num, height as Num, placeholder as Text) as TextInput
  return TextInput {
    x: x, y: y, width: width, height: height, text_size: 18.0,
    text: "", placeholder: placeholder, cursor: 0, active: false, blink: 0.0,
    color: Color.DARK_GRAY, border_color: Color.GRAY, text_color: Color.WHITE
  }.
end

function text_length(input as TextInput) as Int
  return Strings.length(input.text).
end

function draw_text_input(input as TextInput) as Text
  if pointer_pressed() then
    set input.active to inside(input.x, input.y, input.width, input.height).
  end
  if input.active then
    handle_keys(input).
    set input.blink to input.blink + Game.delta().
  end
  let border be input.border_color.
  if input.active then
    set border to Color.SKY.
  end
  Draw.rect_round(input.x, input.y, input.width, input.height, 8, input.color).
  Draw.rect_round_lines(input.x, input.y, input.width, input.height, 8, 2, border).
  Draw.clip(input.x + 8.0, input.y + 2.0, input.width - 16.0, input.height - 4.0).
  let shown be input.text.
  let shown_color be input.text_color.
  if shown == "" then
    set shown to input.placeholder.
    set shown_color to Color.GRAY.
  end
  Draw.text(shown, input.x + 10.0, input.y + input.height / 2.0 - input.text_size / 2.0, input.text_size, shown_color).
  if input.active and input.blink % 1.0 < 0.6 then
    let before be Strings.slice(input.text, 0, input.cursor).
    let cursor_x be input.x + 10.0 + Draw.text_width(before, input.text_size).
    Draw.line(cursor_x, input.y + 8.0, cursor_x, input.y + input.height - 8.0, 2, Color.WHITE).
  end
  Draw.clip_end().
  return input.text.
end

function handle_keys(input as TextInput) as Void
  let typed be Input.typed().
  if typed != "" then
    let newline be Strings.find(typed, "\n").
    if newline >= 0 then
      set typed to Strings.slice(typed, 0, newline).
    end
    let carriage be Strings.find(typed, "\r").
    if carriage >= 0 then
      set typed to Strings.slice(typed, 0, carriage).
    end
    if typed != "" then
      set input.text to Strings.slice(input.text, 0, input.cursor) + typed + Strings.slice(input.text, input.cursor, text_length(input)).
      set input.cursor to input.cursor + Strings.length(typed).
    end
  end
  if Input.pressed("backspace") and input.cursor > 0 then
    set input.text to Strings.slice(input.text, 0, input.cursor - 1) + Strings.slice(input.text, input.cursor, text_length(input)).
    set input.cursor to input.cursor - 1.
  end
  if Input.pressed("delete") and input.cursor < text_length(input) then
    set input.text to Strings.slice(input.text, 0, input.cursor) + Strings.slice(input.text, input.cursor + 1, text_length(input)).
  end
  if Input.pressed("left") and input.cursor > 0 then
    set input.cursor to input.cursor - 1.
  end
  if Input.pressed("right") and input.cursor < text_length(input) then
    set input.cursor to input.cursor + 1.
  end
  if Input.pressed("home") then
    set input.cursor to 0.
  end
  if Input.pressed("end") then
    set input.cursor to text_length(input).
  end
  if Input.pressed("enter") or Input.pressed("escape") then
    set input.active to false.
  end
end

# ---- dialogs and touch controls ---------------------------------------------------------
# One dialog at a time; returns true on the frame its button is clicked.
function draw_dialog(title as Text, message as Text, x as Num, y as Num, width as Num, height as Num, button_text as Text) as Bool
  Draw.rect(0, 0, Window.width(), Window.height(), Color.fade(Color.BLACK, 0.55)).
  draw_panel_border(x, y, width, height, Color.NAVY, Color.GRAY).
  Draw.text_center(title, x + width / 2.0, y + 34.0, 26, Color.WHITE).
  Draw.text_box(message, x + 24.0, y + 64.0, width - 48.0, 18, Color.LIGHT_GRAY, 0.5).
  set dialog_button.x to x + width / 2.0 - 80.0.
  set dialog_button.y to y + height - 58.0.
  set dialog_button.width to 160.0.
  set dialog_button.text to button_text.
  return draw_button(dialog_button).
end

# A virtual joystick fixed at (x, y). Returns [dx, dy] from -1 to 1 and also
# feeds Input's stick_left/stick_right/stick_up/stick_down values.
function virtual_stick(x as Num, y as Num, radius as Num) as List[Num]
  let px be pointer_x().
  let py be pointer_y().
  if pointer_pressed() and distance_to(px, py, x, y) <= radius then
    set stick_active to true.
    set stick_id to current_touch_id().
  end
  if stick_active then
    if stick_id >= 0 then
      let found_x be find_touch_x(stick_id).
      if found_x != null_y() then
        set px to found_x.
        set py to find_touch_y(stick_id).
      else if pointer_released() then
        set stick_active to false.
      end
    else if pointer_released() then
      set stick_active to false.
    end
  end
  let dx be 0.0.
  let dy be 0.0.
  if stick_active then
    set dx to (px - x) / radius.
    set dy to (py - y) / radius.
    let length be Math.sqrt(dx * dx + dy * dy).
    if length > 1.0 then
      set dx to dx / length.
      set dy to dy / length.
    end
    set stick_x to dx.
    set stick_y to dy.
  else
    set stick_x to 0.0.
    set stick_y to 0.0.
  end
  Input.virtual_set("stick_left", Math.max(-stick_x, 0.0)).
  Input.virtual_set("stick_right", Math.max(stick_x, 0.0)).
  Input.virtual_set("stick_up", Math.max(-stick_y, 0.0)).
  Input.virtual_set("stick_down", Math.max(stick_y, 0.0)).
  Draw.circle(x, y, radius, Color.fade(Color.WHITE, 0.12)).
  Draw.circle_lines(x, y, radius, 2, Color.fade(Color.WHITE, 0.35)).
  Draw.circle(x + stick_x * radius, y + stick_y * radius, radius * 0.45, Color.fade(Color.WHITE, 0.45)).
  return [stick_x, stick_y].
end

function distance_to(x1 as Num, y1 as Num, x2 as Num, y2 as Num) as Num
  let dx be x1 - x2.
  let dy be y1 - y2.
  return Math.sqrt(dx * dx + dy * dy).
end

function current_touch_id() as Int
  if Input.touch_count() > 0 then
    return Input.touch_id(0).
  end
  return -1.
end

function find_touch_x(id as Int) as Num
  for i from 0 to Input.touch_count() - 1 do
    if Input.touch_id(i) == id then
      return Input.touch_x(i).
    end
  end
  return null_y().
end

function find_touch_y(id as Int) as Num
  for i from 0 to Input.touch_count() - 1 do
    if Input.touch_id(i) == id then
      return Input.touch_y(i).
    end
  end
  return 0.0.
end

function null_y() as Num
  return -1000000000.0.
end
