# Font: TrueType fonts (.ttf) and bitmap fonts (.fnt or a glyph image).
# The built-in font covers Latin and Persian/Arabic text.

type Font { id as Int }

native font_load(path as Text) as Int.
native font_unload(id as Int) as Void.
native font_select(id as Int) as Void.
native font_has(id as Int, text as Text) as Bool.

function load(path as Text) as Font
  return Font { id: font_load(path) }.
end

# All Draw.text functions use this font from now on.
function select(font as Font) as Void
  font_select(font.id).
end

# Back to the built-in font.
function reset() as Void
  font_select(0).
end

# Does the font contain every character of the text?
function has(font as Font, text as Text) as Bool
  return font_has(font.id, text).
end

function unload(font as Font) as Void
  font_unload(font.id).
end
