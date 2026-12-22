# Animation: frames of a sprite sheet.
#
#   let walk be Animation.make(sheet, 32, 48, 4, 8.0).
#   Animation.update(walk, dt).
#   Animation.draw(walk, sprite.x, sprite.y, 2.0, Color.WHITE).

use Texture.
use Draw.
use Sprite.
use Math.

type Animation {
  texture as Texture,
  frame_width as Num,
  frame_height as Num,
  frames as Int,
  columns as Int,
  fps as Num,
  frame as Int,
  time as Num,
  playing as Bool,
  loop as Bool
}

function make(texture as Texture, frame_width as Num, frame_height as Num, frames as Int, fps as Num) as Animation
  let columns be Math.floor(texture.width / frame_width).
  if columns < 1 then
    set columns to 1.
  end
  if frames < 1 then
    set frames to 1.
  end
  return Animation {
    texture: texture,
    frame_width: frame_width,
    frame_height: frame_height,
    frames: frames,
    columns: columns,
    fps: fps,
    frame: 0,
    time: 0.0,
    playing: true,
    loop: true
  }.
end

function play(animation as Animation) as Void
  set animation.playing to true.
end

function pause(animation as Animation) as Void
  set animation.playing to false.
end

function reset(animation as Animation) as Void
  set animation.frame to 0.
  set animation.time to 0.0.
  set animation.playing to true.
end

function set_frame(animation as Animation, frame as Int) as Void
  if frame < 0 then
    set frame to 0.
  end
  if frame >= animation.frames then
    set frame to animation.frames - 1.
  end
  set animation.frame to frame.
  set animation.time to 0.0.
end

function update(animation as Animation, seconds as Num) as Void
  if not animation.playing or animation.fps <= 0.0 then
    return.
  end
  set animation.time to animation.time + seconds.
  let step be 1.0 / animation.fps.
  while animation.time >= step do
    set animation.time to animation.time - step.
    set animation.frame to animation.frame + 1.
    if animation.frame >= animation.frames then
      if animation.loop then
        set animation.frame to 0.
      else
        set animation.frame to animation.frames - 1.
        set animation.playing to false.
        set animation.time to 0.0.
      end
    end
  end
end

function source_x(animation as Animation) as Num
  return to_num(animation.frame % animation.columns) * animation.frame_width.
end

function source_y(animation as Animation) as Num
  return to_num(animation.frame / animation.columns) * animation.frame_height.
end

function to_num(value as Int) as Num
  return value.
end

function draw(animation as Animation, x as Num, y as Num, scale as Num, tint as Int) as Void
  Draw.texture_part(animation.texture, source_x(animation), source_y(animation), animation.frame_width, animation.frame_height, x, y, animation.frame_width * scale, animation.frame_height * scale, tint).
end

# The current frame as a Sprite at (x, y), top-left origin.
function sprite(animation as Animation, x as Num, y as Num) as Sprite
  let result be Sprite.make(animation.texture, x, y).
  set result.source_x to source_x(animation).
  set result.source_y to source_y(animation).
  set result.source_width to animation.frame_width.
  set result.source_height to animation.frame_height.
  return result.
end
