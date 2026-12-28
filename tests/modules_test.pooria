use Vec2.
use Rect.
use Assets.
use Camera.
use Particles.
use Random.
use Strings.

function Math_abs(value as Num) as Num
  if value < 0.0 then
    return -value.
  end
  return value.
end


let v be Vec2.make(3.0, 4.0).
assert(Vec2.length(v) == 5.0, "vector length").
assert(Vec2.normalized(v).x == 0.6, "vector normalization").
assert(Vec2.dot(v, Vec2.make(1.0, 2.0)) == 11.0, "vector dot product").
let rotated be Vec2.rotate(Vec2.make(1.0, 0.0), 90.0).
assert(Math_abs(rotated.y - 1.0) < 0.000001, "vector rotation").

let rect be Rect.make(10.0, 20.0, 30.0, 40.0).
assert(Rect.contains(rect, 39.0, 59.0), "rect contains a point").
assert(not Rect.contains(rect, 40.0, 20.0), "rect excludes its right edge").
let overlap be Rect.intersection(rect, Rect.make(30.0, 50.0, 30.0, 30.0)).
assert(overlap.x == 30.0 and overlap.y == 50.0 and overlap.width == 10.0 and overlap.height == 10.0, "rect intersection").

let camera be Camera.make(100.0, 50.0).
set camera.zoom to 2.0.
set camera.offset_x to 400.0.
set camera.offset_y to 200.0.
set camera.centered to false.
assert(Camera.to_screen_x(camera, 100.0, 50.0) == 400.0, "camera target maps to the offset").
assert(Camera.to_screen_x(camera, 101.0, 50.0) == 402.0, "camera zoom scales").
assert(Math_abs(Camera.to_world_x(camera, Camera.to_screen_x(camera, 123.0, 77.0), Camera.to_screen_y(camera, 123.0, 77.0)) - 123.0) < 0.000001, "camera round trip").

let particles be Particles.make(100.0, 0.5, 0.0, 10).
Particles.burst(particles, 10.0, 20.0, 3, 50.0, 1.0, 3.0, 0xFFFFFFFF).
assert(Particles.count(particles) == 3, "burst creates particles").
Particles.update(particles, 0.1).
Particles.update(particles, 2.0).
assert(Particles.count(particles) == 0, "particles expire").

Random.seed(42).
let first_random be Random.between(1, 1000000).
Random.seed(42).
assert(Random.between(1, 1000000) == first_random, "seeded random repeats").

let asset_path be "tests/data/hello.txt".
if not Assets.exists(asset_path) then
  set asset_path to "data/hello.txt".
end
assert(Assets.exists(asset_path), "the test asset exists").
let lines be Assets.lines(asset_path).
assert(len(lines) == 2, "the asset has two lines").
assert(lines[0] == "Hello POORIA Game", "the first asset line is read").
assert(Strings.length(lines[1]) > 0, "the second asset line is read").
print("modules ok").
