# Canvas: an off-screen picture to draw on, then draw like any texture.

use Texture.

type Canvas { width as Num, height as Num, texture as Texture }

native canvas_make(width as Int, height as Int) as Int.
native canvas_begin(texture as Texture) as Void.
native canvas_end() as Void.

function make(width as Int, height as Int) as Canvas
  let picture be Texture.wrap(canvas_make(width, height)).
  return Canvas { width: picture.width, height: picture.height, texture: picture }.
end

# Everything drawn until Canvas.finish() goes to the canvas.
function begin(canvas as Canvas) as Void
  canvas_begin(canvas.texture).
end

function finish() as Void
  canvas_end().
end

function unload(canvas as Canvas) as Void
  Texture.unload(canvas.texture).
end
