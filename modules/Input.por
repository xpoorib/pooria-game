# Input: keyboard, mouse, game pads and touch through one set of functions.
# Every key and button has a name: "left", "space", "a", "mouse_left", "pad_a",
# "stick_left", "touch"... docs/input.md lists them all. Actions give your own
# names to any number of them:
#   Input.bind("jump", "space").
#   Input.bind("jump", "pad_a").
#   if Input.pressed("jump") then ... end

native down(name as Text) as Bool.
native pressed(name as Text) as Bool.
native released(name as Text) as Bool.
native axis(negative as Text, positive as Text) as Num.
native value(name as Text) as Num.
native mouse_x() as Num.
native mouse_y() as Num.
native mouse_dx() as Num.
native mouse_dy() as Num.
native wheel() as Num.
native touch_count() as Int.
native touch_x(index as Int) as Num.
native touch_y(index as Int) as Num.
native touch_id(index as Int) as Int.
native bind(action as Text, name as Text) as Void.
native unbind(action as Text) as Void.
native bindings(action as Text) as List[Text].
native is_bound(action as Text) as Bool.
native last_pressed() as Text.
native typed() as Text.
native repeated(name as Text) as Bool.
native deadzone(amount as Num) as Void.
native pad_connected(player as Int) as Bool.
native pad_name(player as Int) as Text.
native pad_value(player as Int, name as Text) as Num.
native pad_pressed(player as Int, name as Text) as Bool.
native virtual_set(name as Text, amount as Num) as Void.
native simulate(name as Text, amount as Num) as Void.
native simulate_mouse(x as Num, y as Num) as Void.
native simulate_touch(id as Int, x as Num, y as Num, touching as Bool) as Void.

# Binds several names at once.
function bind_all(action as Text, names as List[Text]) as Void
  for name in names do
    bind(action, name).
  end
end

# Is the mouse, or any finger, inside a rectangle?
function over(x as Num, y as Num, width as Num, height as Num) as Bool
  return mouse_x() >= x and mouse_x() < x + width and mouse_y() >= y and mouse_y() < y + height.
end
