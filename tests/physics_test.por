use Physics.
use Math.

let world be Physics.earth().
let ground be Physics.body(world, 0.0, -1.0, "static").
Physics.add_box(ground, 20.0, 1.0).
let ball be Physics.body(world, 0.0, 1.5, "dynamic").
Physics.add_circle(ball, 0.5).
let sensor_body be Physics.body(world, 3.0, 1.0, "static").
let sensor be Physics.add_box_sensor(sensor_body, 2.0, 2.0).
let falling be Physics.body(world, 3.0, 3.0, "dynamic").
Physics.add_circle(falling, 0.3).

let saw_hit be false.
let saw_sensor be false.
for i from 1 to 180 do
  Physics.step(world, 1.0 / 60.0).
  if len(Physics.hit_contacts(world)) > 0 then
    set saw_hit to true.
  end
  if len(Physics.sensor_begins(world)) > 0 then
    set saw_sensor to true.
  end
end

assert(Physics.y(ball) > -0.1 and Physics.y(ball) < 0.1, "the ball rests on the ground").
assert(Math.abs(Physics.velocity_y(ball)) < 0.2, "the ball stops moving").
assert(saw_hit, "the landing produced a hit event").
assert(saw_sensor, "the falling ball triggered the sensor").
assert(Physics.is_sensor(sensor), "the sensor shape is a sensor").

let hit be Physics.ray(world, -2.0, 0.0, 2.0, 0.0).
assert(hit.hit, "the ray hits the ball").
assert(hit.body.id == ball.id, "the ray reports the ball body").
assert(Math.abs(hit.x - (-0.5)) < 0.05, "the ray hit is at the ball surface").
assert(len(Physics.overlap(world, -2.0, -2.0, 2.0, 2.0)) >= 2, "the overlap query finds the ball and ground").
assert(Physics.contains(hit.shape, 0.0, 0.0), "the ball contains its center").

let peg be Physics.body(world, 0.0, 4.0, "static").
let swinging be Physics.body(world, 1.0, 4.0, "dynamic").
Physics.add_circle(swinging, 0.25).
let rope be Physics.rope(world, peg, swinging, 0.0, 0.0, 0.0, 0.0).
assert(Physics.joint_valid(rope), "the rope joint is valid").
for i from 1 to 60 do
  Physics.step(world, 1.0 / 60.0).
end
let rope_dx be Physics.x(swinging) - Physics.x(peg).
let rope_dy be Physics.y(swinging) - Physics.y(peg).
let rope_length be Math.sqrt(rope_dx * rope_dx + rope_dy * rope_dy).
assert(rope_length > 0.5 and rope_length < 1.1, "the rope keeps its length").
Physics.destroy_joint(rope).
assert(not Physics.joint_valid(rope), "the destroyed joint is invalid").

Physics.destroy_body(ball).
assert(not Physics.body_valid(ball), "the destroyed body is invalid").
let raised be false.
attempt
  Physics.x(ball).
rescue e as Error
  set raised to true.
end
assert(raised, "using a destroyed body raises an error").

Physics.destroy(world).
print("physics ok").
