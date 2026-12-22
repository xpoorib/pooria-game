# Pong for one or two players.
#
#   left paddle    W / S, left stick, or a finger on the left half
#   right paddle   Up / Down, second game pad, or a finger on the right half

use Game.
use Draw.
use Color.
use Input.
use Sound.
use Random.
use Math.
use Collections.

fix WIDTH be 800.0.
fix HEIGHT be 450.0.
fix PADDLE_W be 14.0.
fix PADDLE_H be 84.0.
fix PADDLE_SPEED be 420.0.
fix COMPUTER_SPEED be 290.0.
fix BALL be 14.0.
fix WINNING_SCORE be 7.

type Paddle { x as Num, y as Num, score as Int, flash as Num }
type Ball { x as Num, y as Num, vx as Num, vy as Num }

let left be Paddle { x: 24.0, y: 183.0, score: 0, flash: 0.0 }.
let right be Paddle { x: 762.0, y: 183.0, score: 0, flash: 0.0 }.
let ball be Ball { x: 400.0, y: 225.0, vx: 0.0, vy: 0.0 }.
let state be "menu".         # menu, serve, play, over
let players be 1.
let countdown be 0.0.
let trail as List[Num] be [].

Game.open("Pong", WIDTH, HEIGHT).
fix hit_sound be Sound.tone("square", 440, 520, 0.07).
fix wall_sound be Sound.tone("square", 260, 260, 0.05).
fix score_sound be Sound.tone("saw", 520, 110, 0.45).
fix start_sound be Sound.tone("triangle", 330, 660, 0.25).

Input.bind_all("left_up", ["w", "stick_up", "pad_up"]).
Input.bind_all("left_down", ["s", "stick_down", "pad_down"]).
Input.bind_all("one_player", ["1", "enter", "space", "pad_a"]).
Input.bind_all("two_players", ["2", "pad_y"]).
Input.bind_all("back", ["escape", "pad_select", "back"]).

# Puts the ball in the middle; it starts moving after a short pause.
function serve(direction as Num) as Void
  let angle be Random.num(-0.6, 0.6).
  set ball.x to WIDTH / 2.0.
  set ball.y to HEIGHT / 2.0.
  set ball.vx to 330.0 * Math.cos(angle) * direction.
  set ball.vy to 330.0 * Math.sin(angle).
  set countdown to 0.8.
  set trail to [].
  set state to "serve".
end

function start(count as Int) as Void
  set players to count.
  for paddle in [left, right] do
    set paddle.y to (HEIGHT - PADDLE_H) / 2.0.
    set paddle.score to 0.
  end
  Sound.play(start_sound).
  if Random.chance(0.5) then
    serve(1.0).
  else
    serve(-1.0).
  end
end

function move(paddle as Paddle, distance as Num) as Void
  set paddle.y to Math.clamp(paddle.y + distance, 0.0, HEIGHT - PADDLE_H).
end

# Moves towards a height, but never faster than `limit`.
function follow(paddle as Paddle, y as Num, limit as Num) as Void
  move(paddle, Math.clamp(y - PADDLE_H / 2.0 - paddle.y, -limit, limit)).
end

function move_paddles(dt as Num) as Void
  move(left, Input.axis("left_up", "left_down") * PADDLE_SPEED * dt).
  if players == 2 then
    let second be Input.pad_value(2, "left_down") - Input.pad_value(2, "left_up").
    move(right, Math.clamp(Input.axis("up", "down") + second, -1.0, 1.0) * PADDLE_SPEED * dt).
  else
    move(left, Input.axis("up", "down") * PADDLE_SPEED * dt).
    if ball.vx > 0.0 and state == "play" then
      follow(right, ball.y, COMPUTER_SPEED * dt).
    else
      follow(right, HEIGHT / 2.0, COMPUTER_SPEED * 0.4 * dt).
    end
  end
  for i from 0 to Input.touch_count() - 1 do
    if Input.touch_x(i) < WIDTH / 2.0 then
      follow(left, Input.touch_y(i), PADDLE_SPEED * 2.0 * dt).
    else if players == 2 then
      follow(right, Input.touch_y(i), PADDLE_SPEED * 2.0 * dt).
    end
  end
end

# The further from the middle the ball hits, the steeper it leaves.
function bounce(paddle as Paddle, direction as Num) as Void
  let offset be (ball.y - paddle.y - PADDLE_H / 2.0) / (PADDLE_H / 2.0).
  let speed be Math.min(Math.sqrt(ball.vx * ball.vx + ball.vy * ball.vy) * 1.06, 900.0).
  let angle be Math.clamp(offset, -1.0, 1.0) * 1.0.
  set ball.vx to speed * Math.cos(angle) * direction.
  set ball.vy to speed * Math.sin(angle).
  set paddle.flash to 1.0.
  Sound.play_with(hit_sound, 0.8, 1.0 + speed / 1800.0, direction * -0.6).
end

function touches(paddle as Paddle) as Bool
  return ball.x + BALL / 2.0 > paddle.x and ball.x - BALL / 2.0 < paddle.x + PADDLE_W and ball.y + BALL / 2.0 > paddle.y and ball.y - BALL / 2.0 < paddle.y + PADDLE_H.
end

function point_for(paddle as Paddle, direction as Num) as Void
  set paddle.score to paddle.score + 1.
  Sound.play(score_sound).
  if paddle.score >= WINNING_SCORE then
    set state to "over".
  else
    serve(direction).
  end
end

# Runs 120 times per second, whatever the frame rate is.
function step(dt as Num) as Void
  if state != "play" then
    return.
  end
  set ball.x to ball.x + ball.vx * dt.
  set ball.y to ball.y + ball.vy * dt.
  if (ball.y < BALL / 2.0 and ball.vy < 0.0) or (ball.y > HEIGHT - BALL / 2.0 and ball.vy > 0.0) then
    set ball.vy to -ball.vy.
    Sound.play(wall_sound).
  end
  if ball.vx < 0.0 and touches(left) then
    bounce(left, 1.0).
  end
  if ball.vx > 0.0 and touches(right) then
    bounce(right, -1.0).
  end
  if ball.x < -BALL then
    point_for(right, 1.0).
  else if ball.x > WIDTH + BALL then
    point_for(left, -1.0).
  end
end

function update(dt as Num) as Void
  set left.flash to Math.max(left.flash - dt * 5.0, 0.0).
  set right.flash to Math.max(right.flash - dt * 5.0, 0.0).
  if state == "menu" or state == "over" then
    if Input.pressed("two_players") or (Input.pressed("touch") and Input.touch_x(0) > WIDTH / 2.0) then
      start(2).
    else if Input.pressed("one_player") or Input.pressed("touch") then
      start(1).
    end
    if Input.pressed("back") then
      Game.quit().
    end
    return.
  end
  if Input.pressed("back") then
    set state to "menu".
    return.
  end
  move_paddles(dt).
  if state == "serve" then
    set countdown to countdown - dt.
    if countdown <= 0.0 then
      set state to "play".
    end
  end
  # remember the last positions of the ball
  Collections.insert(trail, 0, ball.y).
  Collections.insert(trail, 0, ball.x).
  while len(trail) > 24 do
    Collections.pop(trail).
  end
end

function draw_paddle(paddle as Paddle, color as Int) as Void
  Draw.rect_round(paddle.x, paddle.y, PADDLE_W, PADDLE_H, 5, Color.mix(color, Color.WHITE, paddle.flash)).
end

function draw_menu_choice(x as Num, title as Text, hint as Text, color as Int) as Void
  Draw.rect_round(x, 230, 260, 110, 14, Color.fade(color, 0.18)).
  Draw.rect_round_lines(x, 230, 260, 110, 14, 2, color).
  Draw.text_center(title, x + 130.0, 272, 26, Color.WHITE).
  Draw.text_center(hint, x + 130.0, 310, 16, Color.LIGHT_GRAY).
end

function draw() as Void
  Draw.clear(0x0E1226FF).
  for i from 0 to 14 do
    Draw.rect(WIDTH / 2.0 - 2.0, i * 30 + 8, 4, 16, 0xFFFFFF22).
  end
  draw_paddle(left, Color.TEAL).
  draw_paddle(right, Color.ORANGE).

  if state == "menu" or state == "over" then
    if state == "menu" then
      Draw.text_center("PONG", WIDTH / 2.0, 120, 96, Color.WHITE).
    else if left.score > right.score then
      Draw.text_center("Left wins!", WIDTH / 2.0, 110, 64, Color.TEAL).
    else
      Draw.text_center("Right wins!", WIDTH / 2.0, 110, 64, Color.ORANGE).
    end
    if state == "over" then
      Draw.text_center(to_text(left.score) + " : " + to_text(right.score), WIDTH / 2.0, 180, 32, Color.WHITE).
    end
    draw_menu_choice(120, "1 player", "press 1 or tap here", Color.TEAL).
    draw_menu_choice(420, "2 players", "press 2 or tap here", Color.ORANGE).
    Draw.text_center("W / S and Up / Down move the paddles", WIDTH / 2.0, 395, 16, Color.GRAY).
    return.
  end

  Draw.text_center(to_text(left.score), WIDTH / 2.0 - 70.0, 50, 56, Color.fade(Color.TEAL, 0.8)).
  Draw.text_center(to_text(right.score), WIDTH / 2.0 + 70.0, 50, 56, Color.fade(Color.ORANGE, 0.8)).
  for i from 0 to len(trail) / 2 - 1 do
    let strength as Num be 12 - i.
    Draw.circle(trail[i * 2], trail[i * 2 + 1], BALL * strength / 24.0, Color.fade(Color.WHITE, strength / 48.0)).
  end
  Draw.circle(ball.x, ball.y, BALL / 2.0, Color.WHITE).
end

Game.fixed(120, step).
Game.run(update, draw).
