# Texture: images in graphics memory (PNG, JPG, BMP, TGA, GIF, QOI).

type Texture { id as Int, width as Num, height as Num }

native texture_load(path as Text) as Int.
native texture_pixels(width as Int, colors as List[Int]) as Int.
native texture_art(rows as List[Text], keys as Text, colors as List[Int]) as Int.
native texture_width(id as Int) as Num.
native texture_height(id as Int) as Num.
native texture_unload(texture as Texture) as Void.
native texture_smooth(texture as Texture, enabled as Bool) as Void.
native texture_repeat(texture as Texture, enabled as Bool) as Void.

function wrap(id as Int) as Texture
  return Texture { id: id, width: texture_width(id), height: texture_height(id) }.
end

# Loads an image from the assets folder.
function load(path as Text) as Texture
  return wrap(texture_load(path)).
end

# Makes a texture from colours, row by row.
function pixels(width as Int, colors as List[Int]) as Texture
  return wrap(texture_pixels(width, colors)).
end

# Pixel art from text: every character of `keys` stands for one colour, all
# other characters are transparent.
#   Texture.art([".RR.", "RRRR", ".RR."], "R", [Color.RED])
function art(rows as List[Text], keys as Text, colors as List[Int]) as Texture
  return wrap(texture_art(rows, keys, colors)).
end

# Smooth (blurred) or sharp enlargement.
function smooth(texture as Texture, enabled as Bool) as Void
  texture_smooth(texture, enabled).
end

# Repeat the image when a larger area is drawn with Draw.texture_part.
function repeat(texture as Texture, enabled as Bool) as Void
  texture_repeat(texture, enabled).
end

# Frees the memory now. Game.close() does it for all textures.
function unload(texture as Texture) as Void
  texture_unload(texture).
end
