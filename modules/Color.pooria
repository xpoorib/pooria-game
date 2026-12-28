# Color: colours are Int values written as 0xRRGGBBAA.

native rgb(red as Num, green as Num, blue as Num) as Int.
native rgba(red as Num, green as Num, blue as Num, alpha as Num) as Int.
native fade(color as Int, amount as Num) as Int.
native mix(from_color as Int, to_color as Int, amount as Num) as Int.
native hsv(hue as Num, saturation as Num, value as Num) as Int.
native color_part(color as Int, part as Int) as Int.

fix WHITE be 0xFFFFFFFF.
fix BLACK be 0x000000FF.
fix CLEAR be 0x00000000.
fix LIGHT_GRAY be 0xC8C8C8FF.
fix GRAY be 0x828282FF.
fix DARK_GRAY be 0x3C3C46FF.
fix RED be 0xE6293CFF.
fix ORANGE be 0xFF9F1CFF.
fix YELLOW be 0xFFD93DFF.
fix GREEN be 0x3DDC84FF.
fix DARK_GREEN be 0x1B7F4BFF.
fix TEAL be 0x2EC4B6FF.
fix SKY be 0x66BFFFFF.
fix BLUE be 0x2D7DFFFF.
fix NAVY be 0x16213EFF.
fix PURPLE be 0x9B5DE5FF.
fix PINK be 0xFF6FB5FF.
fix BROWN be 0x8B5E3CFF.
fix GOLD be 0xF2B705FF.

function red(color as Int) as Int
  return color_part(color, 0).
end

function green(color as Int) as Int
  return color_part(color, 1).
end

function blue(color as Int) as Int
  return color_part(color, 2).
end

function alpha(color as Int) as Int
  return color_part(color, 3).
end

# amount 0 keeps the colour, 1 is white.
function lighten(color as Int, amount as Num) as Int
  return mix(color, 0xFFFFFF00 + color_part(color, 3), amount).
end

# amount 0 keeps the colour, 1 is black.
function darken(color as Int, amount as Num) as Int
  return mix(color, color_part(color, 3), amount).
end
