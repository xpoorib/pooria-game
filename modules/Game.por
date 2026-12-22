# Game: the window, the main loop and timing.
#
#   use Game.
#   Game.open("My game", 800, 450).
#   Game.run(update, draw).

use Math.

native delta() as Num.
native frame_poll() as Bool.
native frame_begin() as Void.
native frame_end() as Void.
native time_now() as Num.
native fps_now() as Num.
native frame_count() as Int.
native frame_work() as Num.
native quit() as Void.
native is_open() as Bool.
native time_scale(factor as Num) as Void.
native max_delta(seconds as Num) as Void.
native platform_name() as Text.
native framework_version() as Text.
native game_open(title as Text, width as Num, height as Num, flags as Int, scaling as Text) as Void.
native game_close() as Void.
native list_push(items as List[Any], item as Any) as List[Any].

# Window settings, read by Game.open. Change them before opening:
#   set Game.options.scaling to "pixel".
#
# scaling: "fit"     keep the proportions, add bars (default)
#          "pixel"   like fit, but only whole-number zoom, for pixel art
#          "stretch" fill the window
#          "expand"  fill the window by showing more of the world
#          "none"    one unit is one screen pixel
type GameOptions {
  resizable as Bool,
  fullscreen as Bool,
  vsync as Bool,
  antialias as Bool,
  high_dpi as Bool,
  scaling as Text
}
fix options be GameOptions {
  resizable: true,
  fullscreen: false,
  vsync: true,
  antialias: true,
  high_dpi: false,
  scaling: "fit"
}.

function no_step(seconds as Num) as Void
end

let step_length as Num be 0.0.
let step_lag as Num be 0.0.
let step_callback as Func be no_step.
let frame_callbacks as List[Func] be [].

# Opens the window. The game always draws in width x height units, no matter
# how large the window or the phone screen is.
function open(title as Text, width as Num, height as Num) as Void
  let flags be 0.
  if options.resizable then
    set flags to flags + 1.
  end
  if options.fullscreen then
    set flags to flags + 2.
  end
  if options.vsync then
    set flags to flags + 4.
  end
  if options.antialias and options.scaling != "pixel" then
    set flags to flags + 8.
  end
  if options.high_dpi then
    set flags to flags + 16.
  end
  set step_lag to 0.0.
  game_open(title, width, height, flags, options.scaling).
end

# Closes the window and unloads every texture, sound and font.
function close() as Void
  game_close().
end

# Starts a new frame: reads input, measures time and runs fixed steps.
# Returns false when the player closed the window or Game.quit() was called.
function running() as Bool
  if not frame_poll() then
    return false.
  end
  for callback in frame_callbacks do
    callback(delta()).
  end
  if step_length > 0.0 then
    set step_lag to step_lag + delta().
    while step_lag >= step_length do
      step_callback(step_length).
      set step_lag to step_lag - step_length.
    end
  end
  return true.
end

# Runs the game until it ends: update(seconds) moves things, draw() shows them.
function run(update as Func, draw as Func) as Void
  while running() do
    update(delta()).
    frame_begin().
    draw().
    frame_end().
  end
  close().
end

# For a hand-written loop: everything is drawn between these two calls.
function begin_frame() as Void
  frame_begin().
end

function end_frame() as Void
  frame_end().
end

# Calls step(seconds) at a constant rate, independent of the frame rate.
# Use it for physics and anything that must behave the same on every device.
function fixed(steps_per_second as Num, step as Func) as Void
  if steps_per_second <= 0.0 then
    raise "Game.fixed needs a positive rate".
  end
  set step_length to 1.0 / steps_per_second.
  set step_callback to step.
  set step_lag to 0.0.
end

# Position of this frame between two fixed steps (0 to 1), for smooth drawing.
function blend() as Num
  if step_length > 0.0 then
    return step_lag / step_length.
  end
  return 0.0.
end

# Calls callback(seconds) at the start of every frame, before the game updates.
function on_frame(callback as Func) as Void
  list_push(frame_callbacks, callback).
end

# Seconds of game time since the window opened (affected by Game.time_scale).
function time() as Num
  return time_now().
end

# Average frames per second.
function fps() as Int
  return Math.round(fps_now()).
end

# "windows", "linux", "macos", "android" or "web".
function platform() as Text
  return platform_name().
end

function version() as Text
  return framework_version().
end
