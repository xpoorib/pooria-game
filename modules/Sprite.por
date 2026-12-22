# Sprite: a picture with a position, size, rotation and layer.

use Texture.

# x, y          position of the origin
# origin_x/y    0.0 = left/top (default), 0.5 = centre, 1.0 = right/bottom
# source_*      the part of the texture that is shown, in pixels
# layer         Sprite.draw_all shows higher layers in front
type Sprite {
  texture as Texture,
  x as Num,
  y as Num,
  rotation as Num,
  scale_x as Num,
  scale_y as Num,
  origin_x as Num,
  origin_y as Num,
  source_x as Num,
  source_y as Num,
  source_width as Num,
  source_height as Num,
  flip_x as Bool,
  flip_y as Bool,
  tint as Int,
  layer as Int,
  visible as Bool
}

native sprite_draw(sprite as Sprite) as Void.
native sprites_draw(sprites as List[Any], sort_by_y as Bool) as Void.

function make(texture as Texture, x as Num, y as Num) as Sprite
  return Sprite {
    texture: texture,
    x: x,
    y: y,
    rotation: 0.0,
    scale_x: 1.0,
    scale_y: 1.0,
    origin_x: 0.0,
    origin_y: 0.0,
    source_x: 0.0,
    source_y: 0.0,
    source_width: texture.width,
    source_height: texture.height,
    flip_x: false,
    flip_y: false,
    tint: 0xFFFFFFFF,
    layer: 0,
    visible: true
  }.
end

# Moves the origin to the centre, so that x and y are the middle.
function center(sprite as Sprite) as Void
  set sprite.origin_x to 0.5.
  set sprite.origin_y to 0.5.
end

function resize(sprite as Sprite, scale as Num) as Void
  set sprite.scale_x to scale.
  set sprite.scale_y to scale.
end

function draw(sprite as Sprite) as Void
  sprite_draw(sprite).
end

# Draws a whole list in one call, sorted by layer. Sprites outside the screen
# are skipped.
function draw_all(sprites as List[Sprite]) as Void
  sprites_draw(sprites, false).
end

# Like draw_all, but inside a layer sprites that stand lower are in front.
# For top-down games.
function draw_sorted(sprites as List[Sprite]) as Void
  sprites_draw(sprites, true).
end

function width(sprite as Sprite) as Num
  if sprite.scale_x < 0.0 then
    return 0.0 - sprite.source_width * sprite.scale_x.
  end
  return sprite.source_width * sprite.scale_x.
end

function height(sprite as Sprite) as Num
  if sprite.scale_y < 0.0 then
    return 0.0 - sprite.source_height * sprite.scale_y.
  end
  return sprite.source_height * sprite.scale_y.
end

function left(sprite as Sprite) as Num
  return sprite.x - width(sprite) * sprite.origin_x.
end

function top(sprite as Sprite) as Num
  return sprite.y - height(sprite) * sprite.origin_y.
end

# Do the rectangles of two sprites overlap? Rotation is ignored.
function hits(a as Sprite, b as Sprite) as Bool
  return left(a) < left(b) + width(b) and left(b) < left(a) + width(a) and top(a) < top(b) + height(b) and top(b) < top(a) + height(a).
end
