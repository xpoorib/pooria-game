# Camera: a 2D view that follows the player, zooms and turns.
#
#   let camera be Camera.make(0, 0).
#   Camera.center_on(camera, player.x, player.y).
#   Camera.begin(camera).
#   ... draw the world ...
#   Camera.finish().
#   ... draw the interface ...

use Math.
use Window.
use Input.

type Camera {
  x as Num,
  y as Num,
  zoom as Num,
  rotation as Num,
  offset_x as Num,
  offset_y as Num,
  centered as Bool
}

native camera_begin(x as Num, y as Num, zoom as Num, rotation as Num, offset_x as Num, offset_y as Num) as Void.
native camera_end() as Void.

function make(x as Num, y as Num) as Camera
  return Camera { x: x, y: y, zoom: 1.0, rotation: 0.0, offset_x: 0.0, offset_y: 0.0, centered: true }.
end

function make_zoom(x as Num, y as Num, zoom as Num) as Camera
  let camera be make(x, y).
  set camera.zoom to zoom.
  return camera.
end

# Pins the target to a fixed point of the screen instead of the centre.
function set_offset(camera as Camera, offset_x as Num, offset_y as Num) as Void
  set camera.offset_x to offset_x.
  set camera.offset_y to offset_y.
  set camera.centered to false.
end

function center_offset(camera as Camera) as Void
  set camera.centered to true.
end

function offset_x(camera as Camera) as Num
  if camera.centered then
    return Window.width() / 2.0.
  end
  return camera.offset_x.
end

function offset_y(camera as Camera) as Num
  if camera.centered then
    return Window.height() / 2.0.
  end
  return camera.offset_y.
end

function center_on(camera as Camera, x as Num, y as Num) as Void
  set camera.x to x.
  set camera.y to y.
end

function move_by(camera as Camera, dx as Num, dy as Num) as Void
  set camera.x to camera.x + dx.
  set camera.y to camera.y + dy.
end

function zoom_by(camera as Camera, factor as Num) as Void
  set camera.zoom to Math.clamp(camera.zoom * factor, 0.05, 20.0).
end

function set_zoom(camera as Camera, zoom as Num) as Void
  set camera.zoom to Math.clamp(zoom, 0.05, 20.0).
end

function begin(camera as Camera) as Void
  camera_begin(camera.x, camera.y, camera.zoom, camera.rotation, offset_x(camera), offset_y(camera)).
end

function finish() as Void
  camera_end().
end

# World space to game screen space.
function to_screen_x(camera as Camera, x as Num, y as Num) as Num
  let radians be camera.rotation * Math.PI / 180.0.
  let dx be x - camera.x.
  let dy be y - camera.y.
  return offset_x(camera) + camera.zoom * (dx * Math.cos(radians) - dy * Math.sin(radians)).
end

function to_screen_y(camera as Camera, x as Num, y as Num) as Num
  let radians be camera.rotation * Math.PI / 180.0.
  let dx be x - camera.x.
  let dy be y - camera.y.
  return offset_y(camera) + camera.zoom * (dx * Math.sin(radians) + dy * Math.cos(radians)).
end

# Game screen space to world space.
function to_world_x(camera as Camera, x as Num, y as Num) as Num
  let radians be camera.rotation * Math.PI / 180.0.
  let dx be (x - offset_x(camera)) / camera.zoom.
  let dy be (y - offset_y(camera)) / camera.zoom.
  return camera.x + dx * Math.cos(radians) + dy * Math.sin(radians).
end

function to_world_y(camera as Camera, x as Num, y as Num) as Num
  let radians be camera.rotation * Math.PI / 180.0.
  let dx be (x - offset_x(camera)) / camera.zoom.
  let dy be (y - offset_y(camera)) / camera.zoom.
  return camera.y - dx * Math.sin(radians) + dy * Math.cos(radians).
end

function mouse_world_x(camera as Camera) as Num
  return to_world_x(camera, Input.mouse_x(), Input.mouse_y()).
end

function mouse_world_y(camera as Camera) as Num
  return to_world_y(camera, Input.mouse_x(), Input.mouse_y()).
end

# Size of the visible world rectangle (the bounding box for rotated cameras).
function view_width(camera as Camera) as Num
  let radians be camera.rotation * Math.PI / 180.0.
  return (Window.width() * Math.abs(Math.cos(radians)) + Window.height() * Math.abs(Math.sin(radians))) / camera.zoom.
end

function view_height(camera as Camera) as Num
  let radians be camera.rotation * Math.PI / 180.0.
  return (Window.height() * Math.abs(Math.cos(radians)) + Window.width() * Math.abs(Math.sin(radians))) / camera.zoom.
end

function view_left(camera as Camera) as Num
  return camera.x - view_width(camera) / 2.0.
end

function view_top(camera as Camera) as Num
  return camera.y - view_height(camera) / 2.0.
end

# Keeps the view inside a world rectangle (in unrotated views).
function clamp_to(camera as Camera, world_x as Num, world_y as Num, world_width as Num, world_height as Num) as Void
  let half_w be Window.width() / camera.zoom / 2.0.
  let half_h be Window.height() / camera.zoom / 2.0.
  if world_width <= half_w * 2.0 then
    set camera.x to world_x + world_width / 2.0.
  else
    set camera.x to Math.clamp(camera.x, world_x + half_w, world_x + world_width - half_w).
  end
  if world_height <= half_h * 2.0 then
    set camera.y to world_y + world_height / 2.0.
  else
    set camera.y to Math.clamp(camera.y, world_y + half_h, world_y + world_height - half_h).
  end
end
