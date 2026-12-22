/* Box2D 2D physics. Coordinates are metres, x to the right and y up, matching
 * Box2D. Angles cross this boundary in degrees. */
#include "pg.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "box2d/box2d.h"
#include "box2d/collision.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static uint32_t *worlds;
static int n_worlds, cap_worlds;

static void track_world(uint32_t id) {
  if (n_worlds == cap_worlds) {
    cap_worlds = cap_worlds ? cap_worlds * 2 : 8;
    worlds = por_realloc(worlds, (size_t)cap_worlds * sizeof *worlds);
  }
  worlds[n_worlds++] = id;
}

static void untrack_world(uint32_t id) {
  for (int i = 0; i < n_worlds; i++)
    if (worlds[i] == id) {
      worlds[i] = worlds[--n_worlds];
      return;
    }
}

void pg_physics_shutdown(void) {
  for (int i = 0; i < n_worlds; i++) {
    b2WorldId id = b2LoadWorldId(worlds[i]);
    if (b2World_IsValid(id)) b2DestroyWorld(id);
  }
  free(worlds);
  worlds = NULL;
  n_worlds = cap_worlds = 0;
}

static bool rec_int(VM *vm, Value v, const char *type, int64_t *out) {
  Rec *r = pg_rec(vm, v, type, 1);
  if (!r) return false;
  if (r->fields[0].tag != VAL_INT) {
    pg_fail(vm, "type", "a %s id must be an Int", type);
    return false;
  }
  *out = r->fields[0].i;
  return true;
}

static bool get_world(VM *vm, Value v, b2WorldId *out) {
  int64_t packed;
  if (!rec_int(vm, v, "World", &packed)) return false;
  *out = b2LoadWorldId((uint32_t)packed);
  if (!b2World_IsValid(*out)) pg_fail(vm, "handle", "this physics world was already destroyed");
  return !vm->has_error;
}

static bool get_body(VM *vm, Value v, b2BodyId *out) {
  int64_t packed;
  if (!rec_int(vm, v, "Body", &packed)) return false;
  *out = b2LoadBodyId((uint64_t)packed);
  if (!b2Body_IsValid(*out)) pg_fail(vm, "handle", "this physics body was already destroyed");
  return !vm->has_error;
}

static bool get_shape(VM *vm, Value v, b2ShapeId *out) {
  int64_t packed;
  if (!rec_int(vm, v, "Shape", &packed)) return false;
  *out = b2LoadShapeId((uint64_t)packed);
  if (!b2Shape_IsValid(*out)) pg_fail(vm, "handle", "this physics shape was already destroyed");
  return !vm->has_error;
}

static bool get_joint(VM *vm, Value v, b2JointId *out) {
  int64_t packed;
  if (!rec_int(vm, v, "Joint", &packed)) return false;
  *out = b2LoadJointId((uint64_t)packed);
  if (!b2Joint_IsValid(*out)) pg_fail(vm, "handle", "this physics joint was already destroyed");
  return !vm->has_error;
}

static bool in_range(VM *vm, double v, const char *what, double lo, double hi) {
  if (!vm->has_error && (!isfinite(v) || v < lo || v > hi))
    pg_fail(vm, "value", "%s must be between %g and %g (got %g)", what, lo, hi, v);
  return !vm->has_error;
}

static bool coordinate(VM *vm, double v, const char *what) { return in_range(vm, v, what, -1e6, 1e6); }

static b2Pos pos(double x, double y) { return (b2Pos){x, y}; }
static b2Vec2 vec(double x, double y) { return (b2Vec2){(float)x, (float)y}; }
static b2Rot rot_degrees(double degrees) { return b2MakeRot((float)(degrees * M_PI / 180.0)); }
static double angle_degrees(b2Rot r) { return (double)b2Rot_GetAngle(r) * 180.0 / M_PI; }

static bool body_kind(VM *vm, const char *kind, b2BodyType *out) {
  if (strcmp(kind, "static") == 0) *out = b2_staticBody;
  else if (strcmp(kind, "kinematic") == 0) *out = b2_kinematicBody;
  else if (strcmp(kind, "dynamic") == 0) *out = b2_dynamicBody;
  else {
    pg_fail(vm, "value", "unknown body kind '%s' (use static, kinematic or dynamic)", kind);
    return false;
  }
  return true;
}

/* Material and filter arguments shared by every shape creator. */
static bool shape_def(VM *vm, Value *a, int base, b2ShapeDef *def) {
  double density = AN(base), friction = AF(base + 1), restitution = AF(base + 2);
  bool sensor = AB(base + 3);
  int64_t category = AI(base + 4), mask = AI(base + 5), group = AI(base + 6);
  if (vm->has_error) return false;
  if (!in_range(vm, density, "density", 0, 1e9)) return false;
  if (!in_range(vm, friction, "friction", 0, 10)) return false;
  if (!in_range(vm, restitution, "restitution", 0, 2)) return false;
  if (group < INT32_MIN || group > INT32_MAX) {
    pg_fail(vm, "value", "collision group is out of range");
    return false;
  }
  *def = b2DefaultShapeDef();
  def->density = (float)density;
  def->material.friction = friction;
  def->material.restitution = restitution;
  def->filter.categoryBits = (uint64_t)category;
  def->filter.maskBits = (uint64_t)mask;
  def->filter.groupIndex = (int)group;
  def->isSensor = sensor;
  def->enableSensorEvents = true;
  def->enableContactEvents = !sensor;
  def->enableHitEvents = !sensor;
  return true;
}

static Value add_shape(VM *vm, b2ShapeId shape, const char *kind) {
  if (B2_IS_NULL(shape) || !b2Shape_IsValid(shape)) {
    pg_fail(vm, "value", "could not create that %s: check its size and points", kind);
    return val_nil();
  }
  return val_int((int64_t)b2StoreShapeId(shape));
}

/* ---- world and bodies -------------------------------------------------------- */
PG_FN(physics_world) {
  double gx = AN(0), gy = AN(1);
  PG_CHECK();
  if (!coordinate(vm, gx, "gravity x") || !coordinate(vm, gy, "gravity y")) return val_nil();
  b2WorldDef def = b2DefaultWorldDef();
  def.gravity = vec(gx, gy);
  def.workerCount = 1; /* deterministic and simple for games */
  def.enableSleep = true;
  b2WorldId world = b2CreateWorld(&def);
  if (!b2World_IsValid(world)) {
    pg_fail(vm, "physics", "could not create a physics world");
    return val_nil();
  }
  uint32_t packed = b2StoreWorldId(world);
  track_world(packed);
  return val_int((int64_t)packed);
}

PG_FN(physics_destroy_world) {
  b2WorldId world;
  if (!get_world(vm, a[0], &world)) return val_nil();
  untrack_world(b2StoreWorldId(world));
  b2DestroyWorld(world);
  return val_nil();
}

PG_FN(physics_step) {
  b2WorldId world;
  double dt = AN(1);
  if (!get_world(vm, a[0], &world)) return val_nil();
  if (!in_range(vm, dt, "time step", 0, 0.1)) return val_nil();
  if (dt == 0) pg_fail(vm, "value", "the time step must be greater than 0");
  PG_CHECK();
  if (dt > 0) b2World_Step(world, (float)dt, 4);
  return val_nil();
}

PG_FN(physics_body) {
  b2WorldId world;
  const char *kind = AT(1);
  double x = AN(2), y = AN(3), angle = AN(4), gravity_scale = AN(5), linear_damping = AN(6), angular_damping = AN(7);
  bool fixed_rotation = AB(8), bullet = AB(9);
  b2BodyType type;
  if (!get_world(vm, a[0], &world)) return val_nil();
  PG_CHECK();
  if (!body_kind(vm, kind, &type) || !coordinate(vm, x, "position x") || !coordinate(vm, y, "position y") ||
      !in_range(vm, angle, "angle", -1e9, 1e9) || !in_range(vm, gravity_scale, "gravity scale", -100, 100) ||
      !in_range(vm, linear_damping, "linear damping", 0, 1e6) || !in_range(vm, angular_damping, "angular damping", 0, 1e6))
    return val_nil();
  b2BodyDef def = b2DefaultBodyDef();
  def.type = type;
  def.position = pos(x, y);
  def.rotation = rot_degrees(angle);
  def.gravityScale = (float)gravity_scale;
  def.linearDamping = (float)linear_damping;
  def.angularDamping = (float)angular_damping;
  def.isBullet = bullet;
  def.isAwake = true;
  def.motionLocks.angularZ = fixed_rotation;
  b2BodyId body = b2CreateBody(world, &def);
  if (!b2Body_IsValid(body)) {
    pg_fail(vm, "physics", "could not create a %s body", kind);
    return val_nil();
  }
  return val_int((int64_t)b2StoreBodyId(body));
}

PG_FN(physics_destroy_body) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  b2DestroyBody(body);
  return val_nil();
}

PG_FN(physics_body_valid) {
  int64_t packed;
  if (!rec_int(vm, a[0], "Body", &packed)) return val_nil();
  return val_bool(b2Body_IsValid(b2LoadBodyId((uint64_t)packed)));
}

PG_FN(physics_body_kind) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  switch (b2Body_GetType(body)) {
    case b2_staticBody: return pg_text_value(vm, "static");
    case b2_kinematicBody: return pg_text_value(vm, "kinematic");
    default: return pg_text_value(vm, "dynamic");
  }
}

PG_FN(physics_set_body_kind) {
  b2BodyId body;
  const char *kind = AT(1);
  b2BodyType type;
  if (!get_body(vm, a[0], &body) || !body_kind(vm, kind, &type)) return val_nil();
  b2Body_SetType(body, type);
  return val_nil();
}

PG_FN(physics_body_x) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(b2Body_GetPosition(body).x);
}
PG_FN(physics_body_y) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(b2Body_GetPosition(body).y);
}
PG_FN(physics_body_angle) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(angle_degrees(b2Body_GetRotation(body)));
}

PG_FN(physics_set_transform) {
  b2BodyId body;
  double x = AN(1), y = AN(2), angle = AN(3);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x, "position x") || !coordinate(vm, y, "position y") || !in_range(vm, angle, "angle", -1e9, 1e9)) return val_nil();
  b2Body_SetTransform(body, pos(x, y), rot_degrees(angle));
  return val_nil();
}

PG_FN(physics_velocity_x) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(b2Body_GetLinearVelocity(body).x);
}
PG_FN(physics_velocity_y) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(b2Body_GetLinearVelocity(body).y);
}
PG_FN(physics_set_velocity) {
  b2BodyId body;
  double x = AN(1), y = AN(2);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x, "velocity x") || !coordinate(vm, y, "velocity y")) return val_nil();
  b2Body_SetLinearVelocity(body, vec(x, y));
  return val_nil();
}
PG_FN(physics_angular_velocity) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num((double)b2Body_GetAngularVelocity(body) * 180.0 / M_PI);
}
PG_FN(physics_set_angular_velocity) {
  b2BodyId body;
  double degrees = AN(1);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!in_range(vm, degrees, "angular velocity", -1e9, 1e9)) return val_nil();
  b2Body_SetAngularVelocity(body, (float)(degrees * M_PI / 180.0));
  return val_nil();
}

PG_FN(physics_apply_force) {
  b2BodyId body;
  double force_x = AN(1), force_y = AN(2), point_x = AN(3), point_y = AN(4);
  bool wake = AB(5);
  if (!get_body(vm, a[0], &body)) return val_nil();
  PG_CHECK();
  if (!coordinate(vm, force_x, "force x") || !coordinate(vm, force_y, "force y") || !coordinate(vm, point_x, "point x") ||
      !coordinate(vm, point_y, "point y"))
    return val_nil();
  b2Body_ApplyForce(body, vec(force_x, force_y), pos(point_x, point_y), wake);
  return val_nil();
}

PG_FN(physics_apply_impulse) {
  b2BodyId body;
  double impulse_x = AN(1), impulse_y = AN(2), point_x = AN(3), point_y = AN(4);
  bool wake = AB(5);
  if (!get_body(vm, a[0], &body)) return val_nil();
  PG_CHECK();
  if (!coordinate(vm, impulse_x, "impulse x") || !coordinate(vm, impulse_y, "impulse y") || !coordinate(vm, point_x, "point x") ||
      !coordinate(vm, point_y, "point y"))
    return val_nil();
  b2Body_ApplyLinearImpulse(body, vec(impulse_x, impulse_y), pos(point_x, point_y), wake);
  return val_nil();
}

PG_FN(physics_apply_torque) {
  b2BodyId body;
  double torque = AN(1);
  bool wake = AB(2);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!in_range(vm, torque, "torque", -1e12, 1e12)) return val_nil();
  b2Body_ApplyTorque(body, (float)torque, wake);
  return val_nil();
}

PG_FN(physics_mass) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(b2Body_GetMass(body));
}
PG_FN(physics_gravity_scale) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_num(b2Body_GetGravityScale(body));
}
PG_FN(physics_set_gravity_scale) {
  b2BodyId body;
  double scale = AN(1);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!in_range(vm, scale, "gravity scale", -100, 100)) return val_nil();
  b2Body_SetGravityScale(body, (float)scale);
  return val_nil();
}
PG_FN(physics_set_damping) {
  b2BodyId body;
  double linear = AN(1), angular = AN(2);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!in_range(vm, linear, "linear damping", 0, 1e6) || !in_range(vm, angular, "angular damping", 0, 1e6)) return val_nil();
  b2Body_SetLinearDamping(body, (float)linear);
  b2Body_SetAngularDamping(body, (float)angular);
  return val_nil();
}
PG_FN(physics_set_fixed_rotation) {
  b2BodyId body;
  bool fixed = AB(1);
  if (!get_body(vm, a[0], &body)) return val_nil();
  b2MotionLocks locks = b2Body_GetMotionLocks(body);
  locks.angularZ = fixed;
  b2Body_SetMotionLocks(body, locks);
  return val_nil();
}
PG_FN(physics_set_enabled) {
  b2BodyId body;
  bool enabled = AB(1);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (enabled) b2Body_Enable(body);
  else b2Body_Disable(body);
  return val_nil();
}
PG_FN(physics_is_enabled) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_bool(b2Body_IsEnabled(body));
}
PG_FN(physics_set_awake) {
  b2BodyId body;
  bool awake = AB(1);
  if (!get_body(vm, a[0], &body)) return val_nil();
  b2Body_SetAwake(body, awake);
  return val_nil();
}
PG_FN(physics_is_awake) {
  b2BodyId body;
  if (!get_body(vm, a[0], &body)) return val_nil();
  return val_bool(b2Body_IsAwake(body));
}
PG_FN(physics_set_bullet) {
  b2BodyId body;
  bool bullet = AB(1);
  if (!get_body(vm, a[0], &body)) return val_nil();
  b2Body_SetBullet(body, bullet);
  return val_nil();
}

static Value point_value(VM *vm, b2Pos p) {
  List *list = list_new(vm, 2);
  pg_root(vm, list);
  list_push_value(vm, list, val_num(p.x));
  list_push_value(vm, list, val_num(p.y));
  pg_unroot(vm, 1);
  return val_obj(list);
}

PG_FN(physics_world_point) {
  b2BodyId body;
  double x = AN(1), y = AN(2);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x, "point x") || !coordinate(vm, y, "point y")) return val_nil();
  return point_value(vm, b2Body_GetWorldPoint(body, vec(x, y)));
}
PG_FN(physics_local_point) {
  b2BodyId body;
  double x = AN(1), y = AN(2);
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x, "point x") || !coordinate(vm, y, "point y")) return val_nil();
  b2Vec2 local = b2Body_GetLocalPoint(body, pos(x, y));
  return point_value(vm, pos(local.x, local.y));
}

/* ---- shapes ------------------------------------------------------------------ */
PG_FN(physics_add_box) {
  b2BodyId body;
  double width = AN(1), height = AN(2);
  b2ShapeDef def;
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!in_range(vm, width, "box width", 0, 1e6) || !in_range(vm, height, "box height", 0, 1e6) || width == 0 || height == 0) {
    if (!vm->has_error) pg_fail(vm, "value", "a box needs a width and height greater than 0");
    return val_nil();
  }
  if (!shape_def(vm, a, 3, &def)) return val_nil();
  b2Polygon box = b2MakeBox((float)(width / 2), (float)(height / 2));
  return add_shape(vm, b2CreatePolygonShape(body, &def, &box), "box");
}

PG_FN(physics_add_circle) {
  b2BodyId body;
  double x = AN(1), y = AN(2), radius = AN(3);
  b2ShapeDef def;
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x, "center x") || !coordinate(vm, y, "center y") || !in_range(vm, radius, "radius", 0, 1e6) || radius == 0) {
    if (!vm->has_error) pg_fail(vm, "value", "a circle needs a radius greater than 0");
    return val_nil();
  }
  if (!shape_def(vm, a, 4, &def)) return val_nil();
  b2Circle circle = {vec(x, y), (float)radius};
  return add_shape(vm, b2CreateCircleShape(body, &def, &circle), "circle");
}

PG_FN(physics_add_capsule) {
  b2BodyId body;
  double x1 = AN(1), y1 = AN(2), x2 = AN(3), y2 = AN(4), radius = AN(5);
  b2ShapeDef def;
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x1, "point x") || !coordinate(vm, y1, "point y") || !coordinate(vm, x2, "point x") ||
      !coordinate(vm, y2, "point y") || !in_range(vm, radius, "radius", 0, 1e6) || radius == 0) {
    if (!vm->has_error) pg_fail(vm, "value", "a capsule needs a radius greater than 0");
    return val_nil();
  }
  if (!shape_def(vm, a, 6, &def)) return val_nil();
  b2Capsule capsule = {vec(x1, y1), vec(x2, y2), (float)radius};
  return add_shape(vm, b2CreateCapsuleShape(body, &def, &capsule), "capsule");
}

PG_FN(physics_add_segment) {
  b2BodyId body;
  double x1 = AN(1), y1 = AN(2), x2 = AN(3), y2 = AN(4);
  b2ShapeDef def;
  if (!get_body(vm, a[0], &body)) return val_nil();
  if (!coordinate(vm, x1, "point x") || !coordinate(vm, y1, "point y") || !coordinate(vm, x2, "point x") ||
      !coordinate(vm, y2, "point y"))
    return val_nil();
  if (hypot(x2 - x1, y2 - y1) < 1e-6) {
    pg_fail(vm, "value", "a segment needs two different points");
    return val_nil();
  }
  if (!shape_def(vm, a, 5, &def)) return val_nil();
  b2Segment segment = {vec(x1, y1), vec(x2, y2)};
  return add_shape(vm, b2CreateSegmentShape(body, &def, &segment), "segment");
}

PG_FN(physics_add_polygon) {
  b2BodyId body;
  List *points = pg_list(vm, a, 1);
  double radius = AN(2);
  b2ShapeDef def;
  if (!get_body(vm, a[0], &body) || !points) return val_nil();
  if (!in_range(vm, radius, "polygon radius", 0, 1e6)) return val_nil();
  if (points->len < 6 || points->len % 2 != 0 || points->len / 2 > B2_MAX_POLYGON_VERTICES) {
    pg_fail(vm, "value", "a polygon needs 3 to %d points as [x1, y1, x2, y2, ...]", B2_MAX_POLYGON_VERTICES);
    return val_nil();
  }
  b2Vec2 verts[B2_MAX_POLYGON_VERTICES];
  for (int i = 0; i < points->len / 2; i++) {
    double x = pg_as_num(points->items[2 * i]), y = pg_as_num(points->items[2 * i + 1]);
    if (!pg_is_num(points->items[2 * i]) || !pg_is_num(points->items[2 * i + 1]) || !coordinate(vm, x, "point x") ||
        !coordinate(vm, y, "point y"))
      return val_nil();
    verts[i] = vec(x, y);
  }
  if (!shape_def(vm, a, 3, &def)) return val_nil();
  b2Hull hull = b2ComputeHull(verts, points->len / 2);
  if (hull.count < 3) {
    pg_fail(vm, "value", "those points do not form a polygon (they must not be collinear)");
    return val_nil();
  }
  b2Polygon polygon = b2MakePolygon(&hull, (float)radius);
  return add_shape(vm, b2CreatePolygonShape(body, &def, &polygon), "polygon");
}

PG_FN(physics_destroy_shape) {
  b2ShapeId shape;
  if (!get_shape(vm, a[0], &shape)) return val_nil();
  b2DestroyShape(shape, true);
  return val_nil();
}

PG_FN(physics_shape_valid) {
  int64_t packed;
  if (!rec_int(vm, a[0], "Shape", &packed)) return val_nil();
  return val_bool(b2Shape_IsValid(b2LoadShapeId((uint64_t)packed)));
}

PG_FN(physics_shape_body) {
  b2ShapeId shape;
  if (!get_shape(vm, a[0], &shape)) return val_nil();
  return val_int((int64_t)b2StoreBodyId(b2Shape_GetBody(shape)));
}

PG_FN(physics_shape_is_sensor) {
  b2ShapeId shape;
  if (!get_shape(vm, a[0], &shape)) return val_nil();
  return val_bool(b2Shape_IsSensor(shape));
}

PG_FN(physics_shape_contains) {
  b2ShapeId shape;
  double x = AN(1), y = AN(2);
  if (!get_shape(vm, a[0], &shape)) return val_nil();
  if (!coordinate(vm, x, "point x") || !coordinate(vm, y, "point y")) return val_nil();
  return val_bool(b2Shape_TestPoint(shape, pos(x, y)));
}

PG_FN(physics_set_shape_filter) {
  b2ShapeId shape;
  int64_t category = AI(1), mask = AI(2), group = AI(3);
  if (!get_shape(vm, a[0], &shape)) return val_nil();
  PG_CHECK();
  if (group < INT32_MIN || group > INT32_MAX) {
    pg_fail(vm, "value", "collision group is out of range");
    return val_nil();
  }
  b2Shape_SetFilter(shape, (b2Filter){(uint64_t)category, (uint64_t)mask, (int)group});
  return val_nil();
}

/* ---- queries and events -------------------------------------------------------- */
PG_FN(physics_ray) {
  b2WorldId world;
  double x1 = AN(1), y1 = AN(2), x2 = AN(3), y2 = AN(4);
  int64_t category = AI(5), mask = AI(6);
  if (!get_world(vm, a[0], &world)) return val_nil();
  PG_CHECK();
  if (!coordinate(vm, x1, "start x") || !coordinate(vm, y1, "start y") || !coordinate(vm, x2, "end x") ||
      !coordinate(vm, y2, "end y"))
    return val_nil();
  b2QueryFilter filter = {(uint64_t)category, (uint64_t)mask};
  b2RayResult hit = b2World_CastRayClosest(world, pos(x1, y1), vec(x2 - x1, y2 - y1), filter);
  List *list = list_new(vm, 8);
  pg_root(vm, list);
  list_push_value(vm, list, val_bool(hit.hit));
  list_push_value(vm, list, val_num(hit.hit ? hit.fraction : 1));
  list_push_value(vm, list, val_num(hit.hit ? hit.point.x : x2));
  list_push_value(vm, list, val_num(hit.hit ? hit.point.y : y2));
  list_push_value(vm, list, val_num(hit.hit ? hit.normal.x : 0));
  list_push_value(vm, list, val_num(hit.hit ? hit.normal.y : 0));
  list_push_value(vm, list, val_int(hit.hit ? (int64_t)b2StoreBodyId(b2Shape_GetBody(hit.shapeId)) : 0));
  list_push_value(vm, list, val_int(hit.hit ? (int64_t)b2StoreShapeId(hit.shapeId) : 0));
  pg_unroot(vm, 1);
  return val_obj(list);
}

typedef struct { uint64_t *ids; int n, cap; } Overlap;

static bool overlap_collect(b2ShapeId shape, void *context) {
  Overlap *o = context;
  if (o->n == o->cap) {
    o->cap = o->cap ? o->cap * 2 : 32;
    o->ids = por_realloc(o->ids, (size_t)o->cap * sizeof *o->ids);
  }
  o->ids[o->n++] = b2StoreShapeId(shape);
  return true;
}

PG_FN(physics_overlap) {
  b2WorldId world;
  double x1 = AN(1), y1 = AN(2), x2 = AN(3), y2 = AN(4);
  int64_t category = AI(5), mask = AI(6);
  if (!get_world(vm, a[0], &world)) return val_nil();
  PG_CHECK();
  if (!coordinate(vm, x1, "left") || !coordinate(vm, y1, "bottom") || !coordinate(vm, x2, "right") ||
      !coordinate(vm, y2, "top") || x2 < x1 || y2 < y1) {
    if (!vm->has_error) pg_fail(vm, "value", "the rectangle needs left <= right and bottom <= top");
    return val_nil();
  }
  Overlap found = {0};
  b2AABB box = {{(float)x1, (float)y1}, {(float)x2, (float)y2}};
  b2QueryFilter filter = {(uint64_t)category, (uint64_t)mask};
  b2World_OverlapAABB(world, pos(0, 0), box, filter, overlap_collect, &found);
  List *list = list_new(vm, found.n);
  pg_root(vm, list);
  for (int i = 0; i < found.n; i++) list_push_value(vm, list, val_int((int64_t)found.ids[i]));
  pg_unroot(vm, 1);
  free(found.ids);
  return val_obj(list);
}

static Value pair_list(VM *vm, const uint64_t *ids, int count) {
  List *list = list_new(vm, count * 2);
  pg_root(vm, list);
  for (int i = 0; i < count; i++) {
    list_push_value(vm, list, val_int((int64_t)ids[2 * i]));
    list_push_value(vm, list, val_int((int64_t)ids[2 * i + 1]));
  }
  pg_unroot(vm, 1);
  return val_obj(list);
}

PG_FN(physics_contacts) {
  b2WorldId world;
  int64_t which = AI(1);
  if (!get_world(vm, a[0], &world)) return val_nil();
  PG_CHECK();
  if (which < 0 || which > 2) {
    pg_fail(vm, "value", "contact kind must be 0 (begin), 1 (end) or 2 (hit)");
    return val_nil();
  }
  b2ContactEvents events = b2World_GetContactEvents(world);
  uint64_t *ids = por_alloc((size_t)(events.beginCount + events.endCount + events.hitCount) * 2 * sizeof *ids + 1);
  int n = 0;
  if (which == 0)
    for (int i = 0; i < events.beginCount; i++) {
      ids[n++] = b2StoreShapeId(events.beginEvents[i].shapeIdA);
      ids[n++] = b2StoreShapeId(events.beginEvents[i].shapeIdB);
    }
  else if (which == 1)
    for (int i = 0; i < events.endCount; i++) {
      ids[n++] = b2StoreShapeId(events.endEvents[i].shapeIdA);
      ids[n++] = b2StoreShapeId(events.endEvents[i].shapeIdB);
    }
  else
    for (int i = 0; i < events.hitCount; i++) {
      ids[n++] = b2StoreShapeId(events.hitEvents[i].shapeIdA);
      ids[n++] = b2StoreShapeId(events.hitEvents[i].shapeIdB);
    }
  Value out = pair_list(vm, ids, n / 2);
  free(ids);
  return out;
}

PG_FN(physics_sensors) {
  b2WorldId world;
  int64_t which = AI(1);
  if (!get_world(vm, a[0], &world)) return val_nil();
  PG_CHECK();
  if (which < 0 || which > 1) {
    pg_fail(vm, "value", "sensor event kind must be 0 (begin) or 1 (end)");
    return val_nil();
  }
  b2SensorEvents events = b2World_GetSensorEvents(world);
  uint64_t *ids = por_alloc((size_t)(events.beginCount + events.endCount) * 2 * sizeof *ids + 1);
  int n = 0;
  if (which == 0)
    for (int i = 0; i < events.beginCount; i++) {
      ids[n++] = b2StoreShapeId(events.beginEvents[i].sensorShapeId);
      ids[n++] = b2StoreShapeId(events.beginEvents[i].visitorShapeId);
    }
  else
    for (int i = 0; i < events.endCount; i++) {
      ids[n++] = b2StoreShapeId(events.endEvents[i].sensorShapeId);
      ids[n++] = b2StoreShapeId(events.endEvents[i].visitorShapeId);
    }
  Value out = pair_list(vm, ids, n / 2);
  free(ids);
  return out;
}

/* ---- joints --------------------------------------------------------------------- */
static bool joint_bodies(VM *vm, Value *a, b2WorldId *world, b2BodyId *body_a, b2BodyId *body_b, bool *collide) {
  double ax = AN(3), ay = AN(4), bx = AN(5), by = AN(6);
  bool same = false;
  if (!get_world(vm, a[0], world) || !get_body(vm, a[1], body_a) || !get_body(vm, a[2], body_b)) return false;
  *collide = AB(7);
  if (vm->has_error) return false;
  if (!coordinate(vm, ax, "anchor x") || !coordinate(vm, ay, "anchor y") || !coordinate(vm, bx, "anchor x") ||
      !coordinate(vm, by, "anchor y"))
    return false;
  if (B2_ID_EQUALS(*body_a, *body_b)) same = true;
  if (same) {
    pg_fail(vm, "value", "a joint needs two different bodies");
    return false;
  }
  return true;
}

PG_FN(physics_distance_joint) {
  b2WorldId world;
  b2BodyId body_a, body_b;
  bool collide;
  double length = AN(8);
  if (!joint_bodies(vm, a, &world, &body_a, &body_b, &collide)) return val_nil();
  if (!in_range(vm, length, "joint length", 0, 1e6)) return val_nil();
  b2DistanceJointDef def = b2DefaultDistanceJointDef();
  def.base.bodyIdA = body_a;
  def.base.bodyIdB = body_b;
  def.base.localFrameA = (b2Transform){vec(AN(3), AN(4)), {1, 0}};
  def.base.localFrameB = (b2Transform){vec(AN(5), AN(6)), {1, 0}};
  def.base.collideConnected = collide;
  if (length <= 0) {
    b2Pos pa = b2Body_GetWorldPoint(body_a, def.base.localFrameA.p);
    b2Pos pb = b2Body_GetWorldPoint(body_b, def.base.localFrameB.p);
    length = hypot(pb.x - pa.x, pb.y - pa.y);
  }
  def.length = (float)fmax(length, 1e-6);
  b2JointId joint = b2CreateDistanceJoint(world, &def);
  if (!b2Joint_IsValid(joint)) {
    pg_fail(vm, "physics", "could not create the distance joint");
    return val_nil();
  }
  return val_int((int64_t)b2StoreJointId(joint));
}

PG_FN(physics_revolute_joint) {
  b2WorldId world;
  b2BodyId body_a, body_b;
  bool collide;
  if (!joint_bodies(vm, a, &world, &body_a, &body_b, &collide)) return val_nil();
  b2RevoluteJointDef def = b2DefaultRevoluteJointDef();
  def.base.bodyIdA = body_a;
  def.base.bodyIdB = body_b;
  def.base.localFrameA = (b2Transform){vec(AN(3), AN(4)), {1, 0}};
  def.base.localFrameB = (b2Transform){vec(AN(5), AN(6)), {1, 0}};
  def.base.collideConnected = collide;
  b2JointId joint = b2CreateRevoluteJoint(world, &def);
  if (!b2Joint_IsValid(joint)) {
    pg_fail(vm, "physics", "could not create the revolute joint");
    return val_nil();
  }
  return val_int((int64_t)b2StoreJointId(joint));
}

PG_FN(physics_destroy_joint) {
  b2JointId joint;
  if (!get_joint(vm, a[0], &joint)) return val_nil();
  b2DestroyJoint(joint);
  return val_nil();
}

PG_FN(physics_joint_valid) {
  int64_t packed;
  if (!rec_int(vm, a[0], "Joint", &packed)) return val_nil();
  return val_bool(b2Joint_IsValid(b2LoadJointId((uint64_t)packed)));
}

const NativeEntry pg_physics_natives[] = {
    {"physics_world", physics_world, 2},
    {"physics_destroy_world", physics_destroy_world, 1},
    {"physics_step", physics_step, 2},
    {"physics_body", physics_body, 10},
    {"physics_destroy_body", physics_destroy_body, 1},
    {"physics_body_valid", physics_body_valid, 1},
    {"physics_body_kind", physics_body_kind, 1},
    {"physics_set_body_kind", physics_set_body_kind, 2},
    {"physics_body_x", physics_body_x, 1},
    {"physics_body_y", physics_body_y, 1},
    {"physics_body_angle", physics_body_angle, 1},
    {"physics_set_transform", physics_set_transform, 4},
    {"physics_velocity_x", physics_velocity_x, 1},
    {"physics_velocity_y", physics_velocity_y, 1},
    {"physics_set_velocity", physics_set_velocity, 3},
    {"physics_angular_velocity", physics_angular_velocity, 1},
    {"physics_set_angular_velocity", physics_set_angular_velocity, 2},
    {"physics_apply_force", physics_apply_force, 6},
    {"physics_apply_impulse", physics_apply_impulse, 6},
    {"physics_apply_torque", physics_apply_torque, 3},
    {"physics_mass", physics_mass, 1},
    {"physics_gravity_scale", physics_gravity_scale, 1},
    {"physics_set_gravity_scale", physics_set_gravity_scale, 2},
    {"physics_set_damping", physics_set_damping, 3},
    {"physics_set_fixed_rotation", physics_set_fixed_rotation, 2},
    {"physics_set_enabled", physics_set_enabled, 2},
    {"physics_is_enabled", physics_is_enabled, 1},
    {"physics_set_awake", physics_set_awake, 2},
    {"physics_is_awake", physics_is_awake, 1},
    {"physics_set_bullet", physics_set_bullet, 2},
    {"physics_world_point", physics_world_point, 3},
    {"physics_local_point", physics_local_point, 3},
    {"physics_add_box", physics_add_box, 10},
    {"physics_add_circle", physics_add_circle, 11},
    {"physics_add_capsule", physics_add_capsule, 13},
    {"physics_add_segment", physics_add_segment, 12},
    {"physics_add_polygon", physics_add_polygon, 10},
    {"physics_destroy_shape", physics_destroy_shape, 1},
    {"physics_shape_valid", physics_shape_valid, 1},
    {"physics_shape_body", physics_shape_body, 1},
    {"physics_shape_is_sensor", physics_shape_is_sensor, 1},
    {"physics_shape_contains", physics_shape_contains, 3},
    {"physics_set_shape_filter", physics_set_shape_filter, 4},
    {"physics_ray", physics_ray, 7},
    {"physics_overlap", physics_overlap, 7},
    {"physics_contacts", physics_contacts, 2},
    {"physics_sensors", physics_sensors, 2},
    {"physics_distance_joint", physics_distance_joint, 9},
    {"physics_revolute_joint", physics_revolute_joint, 7},
    {"physics_destroy_joint", physics_destroy_joint, 1},
    {"physics_joint_valid", physics_joint_valid, 1},
    {0, 0, 0}};
