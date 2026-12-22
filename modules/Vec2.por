# Vec2: a 2D point or direction.

use Math.

type Vec2 { x as Num, y as Num }

fix ZERO be Vec2 { x: 0.0, y: 0.0 }.

function make(x as Num, y as Num) as Vec2
  return Vec2 { x: x, y: y }.
end

function add(a as Vec2, b as Vec2) as Vec2
  return Vec2 { x: a.x + b.x, y: a.y + b.y }.
end

function sub(a as Vec2, b as Vec2) as Vec2
  return Vec2 { x: a.x - b.x, y: a.y - b.y }.
end

function scale(v as Vec2, factor as Num) as Vec2
  return Vec2 { x: v.x * factor, y: v.y * factor }.
end

function length_squared(v as Vec2) as Num
  return v.x * v.x + v.y * v.y.
end

function length(v as Vec2) as Num
  return Math.sqrt(length_squared(v)).
end

function normalized(v as Vec2) as Vec2
  let size be length(v).
  if size <= 0.0 then
    return Vec2 { x: 0.0, y: 0.0 }.
  end
  return Vec2 { x: v.x / size, y: v.y / size }.
end

function distance(a as Vec2, b as Vec2) as Num
  return length(sub(a, b)).
end

function dot(a as Vec2, b as Vec2) as Num
  return a.x * b.x + a.y * b.y.
end

function cross(a as Vec2, b as Vec2) as Num
  return a.x * b.y - a.y * b.x.
end

function lerp(a as Vec2, b as Vec2, amount as Num) as Vec2
  return Vec2 { x: a.x + (b.x - a.x) * amount, y: a.y + (b.y - a.y) * amount }.
end

# Rotates clockwise by `degrees`, as rotations are drawn on the screen.
function rotate(v as Vec2, degrees as Num) as Vec2
  let radians be degrees * Math.PI / 180.0.
  let cosine be Math.cos(radians).
  let sine be Math.sin(radians).
  return Vec2 { x: v.x * cosine - v.y * sine, y: v.x * sine + v.y * cosine }.
end

function from_angle(degrees as Num, size as Num) as Vec2
  return rotate(Vec2 { x: size, y: 0.0 }, degrees).
end

function angle(v as Vec2) as Num
  return Math.atan2(v.y, v.x) * 180.0 / Math.PI.
end

function equal(a as Vec2, b as Vec2) as Bool
  return a.x == b.x and a.y == b.y.
end
