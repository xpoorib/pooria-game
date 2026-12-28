# Physics: rigid bodies and collisions with Box2D.
#
# Distances are metres, x grows to the right and y grows up. Angles are in
# degrees. Draw sprites with screen_x/screen_y/screen_angle, which turn y up
# into the screen's y down:
#
#   Physics.step(world, 1.0 / 60.0).
#   Draw.rect(Physics.screen_x(body, SCALE, WIDTH / 2.0) - 20,
#             Physics.screen_y(body, SCALE, HEIGHT / 2.0) - 20, 40, 40, Color.RED).
#
# Shapes carry friction, restitution and collision filtering (category and
# mask bit fields). A sensor shape reports overlaps without pushing bodies.

use Conversion.
use Collections.

type World { id as Int }
type Body { id as Int }
type Shape { id as Int }
type Joint { id as Int }
type ShapePair { a as Shape, b as Shape }
type RayHit {
  hit as Bool,
  fraction as Num,
  x as Num,
  y as Num,
  normal_x as Num,
  normal_y as Num,
  body as Body,
  shape as Shape
}

native physics_world(gravity_x as Num, gravity_y as Num) as Int.
native physics_destroy_world(world as World) as Void.
native physics_step(world as World, seconds as Num) as Void.
native physics_body(world as World, kind as Text, x as Num, y as Num, angle as Num, gravity_scale as Num, linear_damping as Num, angular_damping as Num, fixed_rotation as Bool, bullet as Bool) as Int.
native physics_destroy_body(body as Body) as Void.
native physics_body_valid(body as Body) as Bool.
native physics_body_kind(body as Body) as Text.
native physics_set_body_kind(body as Body, kind as Text) as Void.
native physics_body_x(body as Body) as Num.
native physics_body_y(body as Body) as Num.
native physics_body_angle(body as Body) as Num.
native physics_set_transform(body as Body, x as Num, y as Num, angle as Num) as Void.
native physics_velocity_x(body as Body) as Num.
native physics_velocity_y(body as Body) as Num.
native physics_set_velocity(body as Body, x as Num, y as Num) as Void.
native physics_angular_velocity(body as Body) as Num.
native physics_set_angular_velocity(body as Body, degrees_per_second as Num) as Void.
native physics_apply_force(body as Body, force_x as Num, force_y as Num, point_x as Num, point_y as Num, wake as Bool) as Void.
native physics_apply_impulse(body as Body, impulse_x as Num, impulse_y as Num, point_x as Num, point_y as Num, wake as Bool) as Void.
native physics_apply_torque(body as Body, torque as Num, wake as Bool) as Void.
native physics_mass(body as Body) as Num.
native physics_gravity_scale(body as Body) as Num.
native physics_set_gravity_scale(body as Body, scale as Num) as Void.
native physics_set_damping(body as Body, linear as Num, angular as Num) as Void.
native physics_set_fixed_rotation(body as Body, enabled as Bool) as Void.
native physics_set_enabled(body as Body, enabled as Bool) as Void.
native physics_is_enabled(body as Body) as Bool.
native physics_set_awake(body as Body, awake as Bool) as Void.
native physics_is_awake(body as Body) as Bool.
native physics_set_bullet(body as Body, bullet as Bool) as Void.
native physics_world_point(body as Body, x as Num, y as Num) as List[Num].
native physics_local_point(body as Body, x as Num, y as Num) as List[Num].
native physics_add_box(body as Body, width as Num, height as Num, density as Num, friction as Num, restitution as Num, sensor as Bool, category as Int, mask as Int, group as Int) as Int.
native physics_add_circle(body as Body, x as Num, y as Num, radius as Num, density as Num, friction as Num, restitution as Num, sensor as Bool, category as Int, mask as Int, group as Int) as Int.
native physics_add_capsule(body as Body, x1 as Num, y1 as Num, x2 as Num, y2 as Num, radius as Num, density as Num, friction as Num, restitution as Num, sensor as Bool, category as Int, mask as Int, group as Int) as Int.
native physics_add_segment(body as Body, x1 as Num, y1 as Num, x2 as Num, y2 as Num, density as Num, friction as Num, restitution as Num, sensor as Bool, category as Int, mask as Int, group as Int) as Int.
native physics_add_polygon(body as Body, points as List[Num], radius as Num, density as Num, friction as Num, restitution as Num, sensor as Bool, category as Int, mask as Int, group as Int) as Int.
native physics_destroy_shape(shape as Shape) as Void.
native physics_shape_valid(shape as Shape) as Bool.
native physics_shape_body(shape as Shape) as Int.
native physics_shape_is_sensor(shape as Shape) as Bool.
native physics_shape_contains(shape as Shape, x as Num, y as Num) as Bool.
native physics_set_shape_filter(shape as Shape, category as Int, mask as Int, group as Int) as Void.
native physics_ray(world as World, x1 as Num, y1 as Num, x2 as Num, y2 as Num, category as Int, mask as Int) as List[Any].
native physics_overlap(world as World, left as Num, bottom as Num, right as Num, top as Num, category as Int, mask as Int) as List[Int].
native physics_contacts(world as World, kind as Int) as List[Int].
native physics_sensors(world as World, kind as Int) as List[Int].
native physics_distance_joint(world as World, a as Body, b as Body, anchor_a_x as Num, anchor_a_y as Num, anchor_b_x as Num, anchor_b_y as Num, collide as Bool, length as Num) as Int.
native physics_revolute_joint(world as World, a as Body, b as Body, anchor_a_x as Num, anchor_a_y as Num, anchor_b_x as Num, anchor_b_y as Num, collide as Bool) as Int.
native physics_destroy_joint(joint as Joint) as Void.
native physics_joint_valid(joint as Joint) as Bool.

# Creates a world with the given gravity in metres per second squared.
# Earth gravity is (0, -9.8) because y grows up.
function world(gravity_x as Num, gravity_y as Num) as World
  let created be World { id: physics_world(gravity_x, gravity_y) }.
  return created.
end

function earth() as World
  let created be World { id: physics_world(0.0, -9.8) }.
  return created.
end

function destroy(world as World) as Void
  physics_destroy_world(world).
end

# Advances the simulation. Call it with a fixed step, for example from
# Game.fixed(60, step), so that every device simulates in the same way.
function step(world as World, seconds as Num) as Void
  physics_step(world, seconds).
end

# Creates a body. kind is "static", "kinematic" or "dynamic".
function body(world as World, x as Num, y as Num, kind as Text) as Body
  let created be Body { id: physics_body(world, kind, x, y, 0.0, 1.0, 0.0, 0.0, false, false) }.
  return created.
end

function body_angle(world as World, x as Num, y as Num, angle as Num, kind as Text) as Body
  let created be Body { id: physics_body(world, kind, x, y, angle, 1.0, 0.0, 0.0, false, false) }.
  return created.
end

# A moving platform: set_velocity or set_transform drive it.
function platform(world as World, x as Num, y as Num, width as Num, height as Num) as Body
  let created be body(world, x, y, "kinematic").
  add_box(created, width, height).
  return created.
end

function destroy_body(body as Body) as Void
  physics_destroy_body(body).
end

function body_valid(body as Body) as Bool
  return physics_body_valid(body).
end

function kind(body as Body) as Text
  return physics_body_kind(body).
end

function set_kind(body as Body, kind as Text) as Void
  physics_set_body_kind(body, kind).
end

function x(body as Body) as Num
  return physics_body_x(body).
end

function y(body as Body) as Num
  return physics_body_y(body).
end

function angle(body as Body) as Num
  return physics_body_angle(body).
end

function move_to(body as Body, x as Num, y as Num, angle as Num) as Void
  physics_set_transform(body, x, y, angle).
end

function velocity_x(body as Body) as Num
  return physics_velocity_x(body).
end

function velocity_y(body as Body) as Num
  return physics_velocity_y(body).
end

function set_velocity(body as Body, x as Num, y as Num) as Void
  physics_set_velocity(body, x, y).
end

function angular_velocity(body as Body) as Num
  return physics_angular_velocity(body).
end

function set_angular_velocity(body as Body, degrees_per_second as Num) as Void
  physics_set_angular_velocity(body, degrees_per_second).
end

function apply_force(body as Body, force_x as Num, force_y as Num) as Void
  physics_apply_force(body, force_x, force_y, physics_body_x(body), physics_body_y(body), true).
end

function apply_force_at(body as Body, force_x as Num, force_y as Num, point_x as Num, point_y as Num) as Void
  physics_apply_force(body, force_x, force_y, point_x, point_y, true).
end

function apply_impulse(body as Body, impulse_x as Num, impulse_y as Num) as Void
  physics_apply_impulse(body, impulse_x, impulse_y, physics_body_x(body), physics_body_y(body), true).
end

function apply_impulse_at(body as Body, impulse_x as Num, impulse_y as Num, point_x as Num, point_y as Num) as Void
  physics_apply_impulse(body, impulse_x, impulse_y, point_x, point_y, true).
end

function apply_torque(body as Body, torque as Num) as Void
  physics_apply_torque(body, torque, true).
end

function mass(body as Body) as Num
  return physics_mass(body).
end

function gravity_scale(body as Body) as Num
  return physics_gravity_scale(body).
end

function set_gravity_scale(body as Body, scale as Num) as Void
  physics_set_gravity_scale(body, scale).
end

function set_damping(body as Body, linear as Num, angular as Num) as Void
  physics_set_damping(body, linear, angular).
end

function set_fixed_rotation(body as Body, enabled as Bool) as Void
  physics_set_fixed_rotation(body, enabled).
end

function set_enabled(body as Body, enabled as Bool) as Void
  physics_set_enabled(body, enabled).
end

function is_enabled(body as Body) as Bool
  return physics_is_enabled(body).
end

function set_awake(body as Body, awake as Bool) as Void
  physics_set_awake(body, awake).
end

function is_awake(body as Body) as Bool
  return physics_is_awake(body).
end

function set_bullet(body as Body, enabled as Bool) as Void
  physics_set_bullet(body, enabled).
end

# A point fixed on the body, in world coordinates.
function world_point_x(body as Body, x as Num, y as Num) as Num
  return physics_world_point(body, x, y)[0].
end

function world_point_y(body as Body, x as Num, y as Num) as Num
  return physics_world_point(body, x, y)[1].
end

function local_point_x(body as Body, x as Num, y as Num) as Num
  return physics_local_point(body, x, y)[0].
end

function local_point_y(body as Body, x as Num, y as Num) as Num
  return physics_local_point(body, x, y)[1].
end

# Screen coordinates for Draw: scale is pixels per metre and origin is where
# the physics origin (0, 0) appears on the screen.
function screen_x(body as Body, scale as Num, origin_x as Num) as Num
  return origin_x + physics_body_x(body) * scale.
end

function screen_y(body as Body, scale as Num, origin_y as Num) as Num
  return origin_y - physics_body_y(body) * scale.
end

# Screen rotation in clockwise degrees, as Draw and Sprite expect.
function screen_angle(body as Body) as Num
  return -physics_body_angle(body).
end

# ---- shapes -------------------------------------------------------------------
function add_box(body as Body, width as Num, height as Num) as Shape
  let created be Shape { id: physics_add_box(body, width, height, 1.0, 0.6, 0.0, false, 1, -1, 0) }.
  return created.
end

function add_box_with(body as Body, width as Num, height as Num, density as Num, friction as Num, restitution as Num) as Shape
  let created be Shape { id: physics_add_box(body, width, height, density, friction, restitution, false, 1, -1, 0) }.
  return created.
end

function add_box_sensor(body as Body, width as Num, height as Num) as Shape
  let created be Shape { id: physics_add_box(body, width, height, 0.0, 0.0, 0.0, true, 1, -1, 0) }.
  return created.
end

function add_circle(body as Body, radius as Num) as Shape
  let created be Shape { id: physics_add_circle(body, 0.0, 0.0, radius, 1.0, 0.6, 0.0, false, 1, -1, 0) }.
  return created.
end

function add_circle_with(body as Body, radius as Num, density as Num, friction as Num, restitution as Num) as Shape
  let created be Shape { id: physics_add_circle(body, 0.0, 0.0, radius, density, friction, restitution, false, 1, -1, 0) }.
  return created.
end

function add_circle_at(body as Body, x as Num, y as Num, radius as Num) as Shape
  let created be Shape { id: physics_add_circle(body, x, y, radius, 1.0, 0.6, 0.0, false, 1, -1, 0) }.
  return created.
end

function add_circle_sensor(body as Body, radius as Num) as Shape
  let created be Shape { id: physics_add_circle(body, 0.0, 0.0, radius, 0.0, 0.0, 0.0, true, 1, -1, 0) }.
  return created.
end

# A capsule from (x1, y1) to (x2, y2); good for characters.
function add_capsule(body as Body, x1 as Num, y1 as Num, x2 as Num, y2 as Num, radius as Num) as Shape
  let created be Shape { id: physics_add_capsule(body, x1, y1, x2, y2, radius, 1.0, 0.6, 0.0, false, 1, -1, 0) }.
  return created.
end

function add_segment(body as Body, x1 as Num, y1 as Num, x2 as Num, y2 as Num) as Shape
  let created be Shape { id: physics_add_segment(body, x1, y1, x2, y2, 0.0, 0.8, 0.0, false, 1, -1, 0) }.
  return created.
end

# A convex polygon from [x1, y1, x2, y2, ...] in local metres (at most 8 points).
function add_polygon(body as Body, points as List[Num]) as Shape
  let created be Shape { id: physics_add_polygon(body, points, 0.0, 1.0, 0.6, 0.0, false, 1, -1, 0) }.
  return created.
end

function add_polygon_sensor(body as Body, points as List[Num]) as Shape
  let created be Shape { id: physics_add_polygon(body, points, 0.0, 0.0, 0.0, 0.0, true, 1, -1, 0) }.
  return created.
end

function destroy_shape(shape as Shape) as Void
  physics_destroy_shape(shape).
end

function shape_valid(shape as Shape) as Bool
  return physics_shape_valid(shape).
end

function body_of(shape as Shape) as Body
  let created be Body { id: physics_shape_body(shape) }.
  return created.
end

function is_sensor(shape as Shape) as Bool
  return physics_shape_is_sensor(shape).
end

# Is this world point inside the shape?
function contains(shape as Shape, x as Num, y as Num) as Bool
  return physics_shape_contains(shape, x, y).
end

# Collision filtering: category is this shape's bit field, mask says which
# categories it collides with, group groups shapes (negative groups never
# collide with each other, positive groups always collide).
function set_filter(shape as Shape, category as Int, mask as Int, group as Int) as Void
  physics_set_shape_filter(shape, category, mask, group).
end

# ---- queries --------------------------------------------------------------------
function ray(world as World, x1 as Num, y1 as Num, x2 as Num, y2 as Num) as RayHit
  return ray_filtered(world, x1, y1, x2, y2, 1, -1).
end

function ray_filtered(world as World, x1 as Num, y1 as Num, x2 as Num, y2 as Num, category as Int, mask as Int) as RayHit
  let values be physics_ray(world, x1, y1, x2, y2, category, mask).
  let found be RayHit {
    hit: Conversion.expect_bool(values[0]),
    fraction: Conversion.expect_num(values[1]),
    x: Conversion.expect_num(values[2]),
    y: Conversion.expect_num(values[3]),
    normal_x: Conversion.expect_num(values[4]),
    normal_y: Conversion.expect_num(values[5]),
    body: Body { id: Conversion.expect_int(values[6]) },
    shape: Shape { id: Conversion.expect_int(values[7]) }
  }.
  return found.
end

# Shapes overlapping a rectangle (x1, y1) to (x2, y2), y up.
function overlap(world as World, x1 as Num, y1 as Num, x2 as Num, y2 as Num) as List[Shape]
  return overlap_filtered(world, x1, y1, x2, y2, 1, -1).
end

function overlap_filtered(world as World, x1 as Num, y1 as Num, x2 as Num, y2 as Num, category as Int, mask as Int) as List[Shape]
  let ids be physics_overlap(world, x1, y1, x2, y2, category, mask).
  let shapes as List[Shape] be [].
  for id in ids do
    Collections.push(shapes, Shape { id: id }).
  end
  return shapes.
end

function fold_pairs(ids as List[Int]) as List[ShapePair]
  let pairs as List[ShapePair] be [].
  let i be 0.
  while i + 1 < len(ids) do
    Collections.push(pairs, ShapePair { a: Shape { id: ids[i] }, b: Shape { id: ids[i + 1] } }).
    set i to i + 2.
  end
  return pairs.
end

# Contacts from the last step: touching, just separated, or hit hard.
function begin_contacts(world as World) as List[ShapePair]
  return fold_pairs(physics_contacts(world, 0)).
end

function end_contacts(world as World) as List[ShapePair]
  return fold_pairs(physics_contacts(world, 1)).
end

function hit_contacts(world as World) as List[ShapePair]
  return fold_pairs(physics_contacts(world, 2)).
end

# Sensor overlaps from the last step; each pair is (sensor, visitor).
function sensor_begins(world as World) as List[ShapePair]
  return fold_pairs(physics_sensors(world, 0)).
end

function sensor_ends(world as World) as List[ShapePair]
  return fold_pairs(physics_sensors(world, 1)).
end

# ---- joints -----------------------------------------------------------------------
# Anchors are points on the bodies, in local metres.
function rope(world as World, first as Body, second as Body, ax as Num, ay as Num, b_x as Num, b_y as Num) as Joint
  let created be Joint { id: physics_distance_joint(world, first, second, ax, ay, b_x, b_y, false, 0.0) }.
  return created.
end

function spring(world as World, first as Body, second as Body, ax as Num, ay as Num, b_x as Num, b_y as Num, length as Num) as Joint
  let created be Joint { id: physics_distance_joint(world, first, second, ax, ay, b_x, b_y, false, length) }.
  return created.
end

# A hinge: b can turn around the anchor on a.
function hinge(world as World, first as Body, second as Body, ax as Num, ay as Num, b_x as Num, b_y as Num) as Joint
  let created be Joint { id: physics_revolute_joint(world, first, second, ax, ay, b_x, b_y, false) }.
  return created.
end

function rigid(world as World, first as Body, second as Body, ax as Num, ay as Num, b_x as Num, b_y as Num, length as Num) as Joint
  let created be Joint { id: physics_distance_joint(world, first, second, ax, ay, b_x, b_y, true, length) }.
  return created.
end

function destroy_joint(joint as Joint) as Void
  physics_destroy_joint(joint).
end

function joint_valid(joint as Joint) as Bool
  return physics_joint_valid(joint).
end
