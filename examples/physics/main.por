# Physics sandbox. Click or tap to drop the selected shape, press B for a
# box, C for a circle, P to pause and R to start again.

use Game.
use Draw.
use Color.
use Input.
use Physics.
use UI.
use Random.
use Collections.
use Math.

fix WIDTH be 800.0.
fix HEIGHT be 450.0.
fix SCALE be 50.0.
fix ORIGIN_X be 400.0.
fix ORIGIN_Y be 360.0.

type Item {
  body as Body,
  kind as Text,
  width as Num,
  height as Num,
  radius as Num,
  color as Int
}

let world be Physics.earth().
let ground be Physics.body(world, 0.0, -0.5, "static").
let items as List[Item] be [].
let paused be false.
let next_kind be "box".
let box_button be UI.make_button(16, 12, 110, 36, "Box").
let ball_button be UI.make_button(134, 12, 110, 36, "Ball").
let pause_button be UI.make_button(560, 12, 110, 36, "Pause").
let reset_button be UI.make_button(678, 12, 110, 36, "Reset").

Physics.add_box(ground, 16.0, 1.0).
let left_wall be Physics.body(world, -8.0, 4.0, "static").
Physics.add_box(left_wall, 0.5, 9.0).
let right_wall be Physics.body(world, 8.0, 4.0, "static").
Physics.add_box(right_wall, 0.5, 9.0).
let ramp be Physics.body_angle(world, -3.0, 2.2, -14.0, "static").
Physics.add_box(ramp, 4.0, 0.35).

Game.open("Physics sandbox", WIDTH, HEIGHT).

function add_item(x as Num, y as Num, kind as Text) as Void
  let color be Random.pick([Color.RED, Color.ORANGE, Color.YELLOW, Color.GREEN, Color.SKY, Color.PINK, Color.PURPLE]).
  if kind == "ball" then
    let body be Physics.body(world, x, y, "dynamic").
    let radius be Random.num(0.28, 0.5).
    Physics.add_circle(body, radius).
    Collections.push(items, Item { body: body, kind: kind, width: 0.0, height: 0.0, radius: radius, color: color }).
  else
    let body be Physics.body(world, x, y, "dynamic").
    let width be Random.num(0.6, 1.1).
    let height be Random.num(0.6, 1.1).
    Physics.add_box(body, width, height).
    Collections.push(items, Item { body: body, kind: kind, width: width, height: height, radius: 0.0, color: color }).
  end
end

function clear_items() as Void
  for item in items do
    Physics.destroy_body(item.body).
  end
  while len(items) > 0 do
    Collections.pop(items).
  end
end

function step_world(seconds as Num) as Void
  if not paused then
    Physics.step(world, seconds).
  end
end

function update(seconds as Num) as Void
  if Input.pressed("b") then
    set next_kind to "box".
  end
  if Input.pressed("c") then
    set next_kind to "ball".
  end
  if Input.pressed("p") then
    set paused to not paused.
  end
  if Input.pressed("r") then
    clear_items().
    seed_demo().
  end
  if Input.pressed("mouse_left") or Input.pressed("touch") then
    if Input.mouse_y() > 60.0 then
      add_item((Input.mouse_x() - ORIGIN_X) / SCALE, (ORIGIN_Y - Input.mouse_y()) / SCALE, next_kind).
    end
  end
  let i be len(items) - 1.
  while i >= 0 do
    if Physics.y(items[i].body) < -20.0 then
      Physics.destroy_body(items[i].body).
      Collections.remove_at(items, i).
    end
    set i to i - 1.
  end
end

function seed_demo() as Void
  add_item(-3.4, 5.4, "box").
  add_item(-3.3, 6.5, "box").
  add_item(-3.5, 7.6, "ball").
  add_item(2.4, 5.0, "ball").
  add_item(3.3, 6.2, "box").
  add_item(0.4, 7.8, "box").
end

function draw_item(item as Item) as Void
  if item.kind == "ball" then
    Draw.circle(Physics.screen_x(item.body, SCALE, ORIGIN_X), Physics.screen_y(item.body, SCALE, ORIGIN_Y), item.radius * SCALE, item.color).
  else
    Draw.rect_rotated(Physics.screen_x(item.body, SCALE, ORIGIN_X), Physics.screen_y(item.body, SCALE, ORIGIN_Y),
                      item.width * SCALE, item.height * SCALE, Physics.screen_angle(item.body), item.color).
  end
end

function draw() as Void
  Draw.clear(0x10182EFF).
  Draw.rect(0.0, ORIGIN_Y + 0.0, WIDTH, HEIGHT - ORIGIN_Y, Color.DARK_GRAY).
  Draw.rect(0.0, ORIGIN_Y, 12, HEIGHT - ORIGIN_Y, Color.GRAY).
  Draw.rect(WIDTH - 12.0, ORIGIN_Y - 225.0, 12, 225, Color.GRAY).
  Draw.rect_rotated(ORIGIN_X - 3.0 * SCALE, ORIGIN_Y - 2.2 * SCALE, 4.0 * SCALE, 0.35 * SCALE, Physics.screen_angle(ramp), Color.BROWN).
  for item in items do
    draw_item(item).
  end
  set box_button.text_color to Color.WHITE.
  if UI.draw_button(box_button) then
    set next_kind to "box".
  end
  if UI.draw_button(ball_button) then
    set next_kind to "ball".
  end
  if UI.draw_button(pause_button) then
    set paused to not paused.
  end
  if UI.draw_button(reset_button) then
    clear_items().
    seed_demo().
  end
  Draw.text("Click or tap to drop a " + next_kind + ". B box, C ball, P pause, R reset.", 16, 58, 16, Color.LIGHT_GRAY).
  if paused then
    Draw.text_center("Paused", WIDTH / 2.0, HEIGHT / 2.0, 42, Color.WHITE).
  end
end

seed_demo().
Game.fixed(60, step_world).
Game.run(update, draw).
