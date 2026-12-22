# Rect: an axis-aligned rectangle. y grows downwards, as on the screen.

use Math.
use Vec2.

type Rect { x as Num, y as Num, width as Num, height as Num }

fix EMPTY be Rect { x: 0.0, y: 0.0, width: 0.0, height: 0.0 }.

function make(x as Num, y as Num, width as Num, height as Num) as Rect
  return Rect { x: x, y: y, width: width, height: height }.
end

function right(rect as Rect) as Num
  return rect.x + rect.width.
end

function bottom(rect as Rect) as Num
  return rect.y + rect.height.
end

function center_x(rect as Rect) as Num
  return rect.x + rect.width / 2.0.
end

function center_y(rect as Rect) as Num
  return rect.y + rect.height / 2.0.
end

function center(rect as Rect) as Vec2
  return Vec2 { x: center_x(rect), y: center_y(rect) }.
end

function contains(rect as Rect, x as Num, y as Num) as Bool
  return x >= rect.x and x < rect.x + rect.width and y >= rect.y and y < rect.y + rect.height.
end

function contains_rect(rect as Rect, other as Rect) as Bool
  return other.x >= rect.x and other.y >= rect.y and right(other) <= right(rect) and bottom(other) <= bottom(rect).
end

function overlaps(a as Rect, b as Rect) as Bool
  return a.x < right(b) and b.x < right(a) and a.y < bottom(b) and b.y < bottom(a).
end

function intersection(a as Rect, b as Rect) as Rect
  let x1 be Math.max(a.x, b.x).
  let y1 be Math.max(a.y, b.y).
  let x2 be Math.min(right(a), right(b)).
  let y2 be Math.min(bottom(a), bottom(b)).
  if x2 <= x1 or y2 <= y1 then
    return Rect { x: x1, y: y1, width: 0.0, height: 0.0 }.
  end
  return Rect { x: x1, y: y1, width: x2 - x1, height: y2 - y1 }.
end

function union(a as Rect, b as Rect) as Rect
  let x1 be Math.min(a.x, b.x).
  let y1 be Math.min(a.y, b.y).
  let x2 be Math.max(right(a), right(b)).
  let y2 be Math.max(bottom(a), bottom(b)).
  return Rect { x: x1, y: y1, width: x2 - x1, height: y2 - y1 }.
end

# A copy grown (or shrunk, with a negative amount) on every side.
function grow(rect as Rect, amount as Num) as Rect
  return Rect { x: rect.x - amount, y: rect.y - amount, width: rect.width + amount * 2.0, height: rect.height + amount * 2.0 }.
end

function moved(rect as Rect, dx as Num, dy as Num) as Rect
  return Rect { x: rect.x + dx, y: rect.y + dy, width: rect.width, height: rect.height }.
end
