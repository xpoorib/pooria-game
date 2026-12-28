# Window: size, title, fullscreen, cursor, clipboard and screenshots.
# Sizes are in game units unless a name says pixels.

native window_width() as Num.
native window_height() as Num.
native window_scale() as Num.
native window_pixel_width() as Int.
native window_pixel_height() as Int.
native window_title(title as Text) as Void.
native window_focused() as Bool.
native window_resized() as Bool.
native window_refresh_rate() as Int.
native window_resize(width as Int, height as Int) as Void.
native window_logical_size(width as Num, height as Num) as Void.
native window_scaling(mode as Text) as Void.
native window_fullscreen(enabled as Bool) as Void.
native window_is_fullscreen() as Bool.
native window_cursor(visible as Bool) as Void.
native window_capture_mouse(enabled as Bool) as Void.
native window_icon(path as Text) as Void.
native window_screenshot(path as Text) as Void.
native window_pixel(x as Num, y as Num) as Int.
native clipboard() as Text.
native clipboard_set(text as Text) as Void.
native fps_limit(frames_per_second as Int) as Void.

# The size the game draws in.
function width() as Num
  return window_width().
end

function height() as Num
  return window_height().
end

# Screen pixels per game unit.
function scale() as Num
  return window_scale().
end

function title(text as Text) as Void
  window_title(text).
end

# Changes the size of the window itself, in screen pixels.
function resize(width as Int, height as Int) as Void
  window_resize(width, height).
end

# Changes the size the game draws in.
function game_size(width as Num, height as Num) as Void
  window_logical_size(width, height).
end

# "fit", "pixel", "stretch", "expand" or "none"; see Game.options.
function scaling(mode as Text) as Void
  window_scaling(mode).
end

function fullscreen(enabled as Bool) as Void
  window_fullscreen(enabled).
end

function is_fullscreen() as Bool
  return window_is_fullscreen().
end

function toggle_fullscreen() as Void
  window_fullscreen(not window_is_fullscreen()).
end

function focused() as Bool
  return window_focused().
end

# True in the frame after the player changed the window size.
function resized() as Bool
  return window_resized().
end

function show_cursor(visible as Bool) as Void
  window_cursor(visible).
end

# Hides the cursor and keeps it inside the window; read Input.mouse_dx/dy.
function capture_mouse(enabled as Bool) as Void
  window_capture_mouse(enabled).
end

function icon(path as Text) as Void
  window_icon(path).
end

# Saves the current picture as a PNG file.
function screenshot(path as Text) as Void
  window_screenshot(path).
end

# The colour shown at a position; slow, meant for tests.
function pixel(x as Num, y as Num) as Int
  return window_pixel(x, y).
end

# 0 = follow the monitor.
function limit_fps(frames_per_second as Int) as Void
  fps_limit(frames_per_second).
end
