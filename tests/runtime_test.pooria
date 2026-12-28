use Game.
use Draw.
use Color.
use Texture.
use Sprite.
use Window.
use Input.
use Canvas.
use UI.
use Strings.

set Game.options.scaling to "pixel".
Game.open("Runtime test", 320, 180).
Input.bind("jump", "space").
Input.simulate("space", 1.0).
Input.simulate_mouse(100.0, 40.0).

let face be Texture.art(["..YYYY..", ".YYYYYY.", "YYKYYKYY", "YYYYYYYY", "YKYYYYKY", "YYKKKKYY", ".YYYYYY.", "..YYYY.."],
                         "YK", [Color.YELLOW, Color.BLACK]).
assert(face.width == 8.0 and face.height == 8.0, "pixel art texture size").
let hero be Sprite.make(face, 160, 90).
Sprite.center(hero).
Sprite.resize(hero, 4).
let canvas be Canvas.make(32, 32).
let slider be UI.make_slider(16.0, 150.0, 120.0, 0.25, 0.0, 1.0).
let frames_seen be 0.

while Game.running() do
  set frames_seen to frames_seen + 1.
  if Game.frame_count() == 0 then
    assert(Input.pressed("jump"), "simulated input is seen in the first frame").
    assert(Input.mouse_x() == 100.0 and Input.mouse_y() == 40.0, "simulated mouse position").
  end
  Game.begin_frame().
  Draw.clear(Color.NAVY).
  Draw.rect(10, 10, 20, 20, Color.RED).
  Sprite.draw(hero).
  Canvas.begin(canvas).
  Draw.clear(Color.GREEN).
  Draw.rect(4, 4, 10, 10, Color.RED).
  Canvas.finish().
  Draw.texture(canvas.texture, 220, 20).
  Draw.text("سلام دنیا", 16, 70, 22, Color.WHITE).
  assert(Draw.text_width("Hello", 20.0) > 0.0, "text can be measured").
  assert(Strings.length(Draw.visual("سلام")) == 3, "Persian text is joined and ordered").
  UI.draw_slider(slider).
  UI.draw_progress(160.0, 150.0, 120.0, 10.0, 0.5, Color.GREEN, Color.DARK_GRAY).
  if frames_seen == 2 then
    let pixel be Window.pixel(15, 15).
    assert(Color.red(pixel) > 200 and Color.green(pixel) < 80, "a red rectangle is drawn at (15, 15)").
    let canvas_pixel be Window.pixel(225, 25).
    assert(Color.red(canvas_pixel) > 200, "the canvas texture is drawn").
  end
  Game.end_frame().
  if frames_seen >= 5 then
    Game.quit().
  end
end

assert(frames_seen >= 5, "the game loop ran for several frames").
Texture.unload(face).
Canvas.unload(canvas).
print("runtime ok").
