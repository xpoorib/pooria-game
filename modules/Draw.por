# Draw: shapes, textures and text. Call these inside draw().
# Positions and sizes are game units, angles are clockwise degrees and colours
# are 0xRRGGBBAA values, see the Color module.

use Texture.

native rect(x as Num, y as Num, width as Num, height as Num, color as Int) as Void.
native circle(x as Num, y as Num, radius as Num, color as Int) as Void.
native text(text as Text, x as Num, y as Num, size as Num, color as Int) as Void.
native texture(texture as Texture, x as Num, y as Num) as Void.
native clear(color as Int) as Void.
native line(x1 as Num, y1 as Num, x2 as Num, y2 as Num, thickness as Num, color as Int) as Void.
native text_center(text as Text, x as Num, y as Num, size as Num, color as Int) as Void.
native text_right(text as Text, x as Num, y as Num, size as Num, color as Int) as Void.
native texture_rect(texture as Texture, x as Num, y as Num, width as Num, height as Num, tint as Int) as Void.
native texture_part(texture as Texture, from_x as Num, from_y as Num, from_width as Num, from_height as Num, x as Num, y as Num, width as Num, height as Num, tint as Int) as Void.
native texture_rotated(texture as Texture, center_x as Num, center_y as Num, width as Num, height as Num, angle as Num, tint as Int) as Void.
native rect_lines(x as Num, y as Num, width as Num, height as Num, thickness as Num, color as Int) as Void.
native rect_round(x as Num, y as Num, width as Num, height as Num, radius as Num, color as Int) as Void.
native rect_round_lines(x as Num, y as Num, width as Num, height as Num, radius as Num, thickness as Num, color as Int) as Void.
native rect_rotated(center_x as Num, center_y as Num, width as Num, height as Num, angle as Num, color as Int) as Void.
native rect_gradient(x as Num, y as Num, width as Num, height as Num, top as Int, bottom as Int) as Void.
native circle_lines(x as Num, y as Num, radius as Num, thickness as Num, color as Int) as Void.
native ellipse(x as Num, y as Num, radius_x as Num, radius_y as Num, color as Int) as Void.
native arc(x as Num, y as Num, inner_radius as Num, outer_radius as Num, start_angle as Num, end_angle as Num, color as Int) as Void.
native triangle(x1 as Num, y1 as Num, x2 as Num, y2 as Num, x3 as Num, y3 as Num, color as Int) as Void.
native polygon(points as List[Num], color as Int) as Void.
native polyline(points as List[Num], thickness as Num, color as Int) as Void.
native text_anchor(text as Text, x as Num, y as Num, size as Num, color as Int, align_x as Num, align_y as Num) as Void.
native text_box(text as Text, x as Num, y as Num, width as Num, size as Num, color as Int, align as Num) as Num.
native text_box_height(text as Text, width as Num, size as Num) as Num.
native text_width(text as Text, size as Num) as Num.
native text_line_height(size as Num) as Num.
native clip(x as Num, y as Num, width as Num, height as Num) as Void.
native clip_end() as Void.
native blend(mode as Text) as Void.
native text_visual(text as Text) as Text.

# The text in the order it is drawn (contextual Arabic forms, right-to-left
# ordering). Mainly for tests and debugging.
function visual(text as Text) as Text
  return text_visual(text).
end
