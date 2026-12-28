# Tilemap: a grid of tiles from one texture atlas.
#
#   let map be Tilemap.make(tiles, 32, 32, [1, 2, 0, 3, ...], 20).
#   Tilemap.draw_view(map, camera.x - 400, camera.y - 225, 800, 450).
#
# Tile 0 is empty; tile n uses the (n-1)th picture in the atlas, row by row.

use Texture.
use Draw.
use Math.

type Tilemap {
  texture as Texture,
  tile_width as Num,
  tile_height as Num,
  columns as Int,
  width_tiles as Int,
  height_tiles as Int,
  tiles as List[Int],
  x as Num,
  y as Num
}

function make(texture as Texture, tile_width as Num, tile_height as Num, tiles as List[Int], width_tiles as Int) as Tilemap
  let columns be Math.floor(texture.width / tile_width).
  if columns < 1 then
    set columns to 1.
  end
  let rows be (len(tiles) + width_tiles - 1) / width_tiles.
  return Tilemap {
    texture: texture,
    tile_width: tile_width,
    tile_height: tile_height,
    columns: columns,
    width_tiles: width_tiles,
    height_tiles: rows,
    tiles: tiles,
    x: 0.0,
    y: 0.0
  }.
end

function get(map as Tilemap, tile_x as Int, tile_y as Int) as Int
  if tile_x < 0 or tile_y < 0 or tile_x >= map.width_tiles or tile_y >= map.height_tiles then
    return 0.
  end
  let index be tile_y * map.width_tiles + tile_x.
  if index < 0 or index >= len(map.tiles) then
    return 0.
  end
  return map.tiles[index].
end

function put(map as Tilemap, tile_x as Int, tile_y as Int, value as Int) as Void
  if tile_x < 0 or tile_y < 0 or tile_x >= map.width_tiles or tile_y >= map.height_tiles then
    return.
  end
  let index be tile_y * map.width_tiles + tile_x.
  if index >= 0 and index < len(map.tiles) then
    set map.tiles[index] to value.
  end
end

function tile_at(map as Tilemap, x as Num, y as Num) as Int
  if map.tile_width <= 0.0 or map.tile_height <= 0.0 then
    return 0.
  end
  return get(map, Math.floor((x - map.x) / map.tile_width), Math.floor((y - map.y) / map.tile_height)).
end

function draw_tile(map as Tilemap, tile_x as Int, tile_y as Int) as Void
  let value be get(map, tile_x, tile_y).
  if value <= 0 then
    return.
  end
  let atlas_index be value - 1.
  let source_x be to_num(atlas_index % map.columns) * map.tile_width.
  let source_y be to_num(atlas_index / map.columns) * map.tile_height.
  Draw.texture_part(map.texture, source_x, source_y, map.tile_width, map.tile_height, map.x + to_num(tile_x) * map.tile_width, map.y + to_num(tile_y) * map.tile_height, map.tile_width, map.tile_height, 0xFFFFFFFF).
end

function to_num(value as Int) as Num
  return value.
end

function min_int(a as Int, b as Int) as Int
  if a < b then
    return a.
  end
  return b.
end

function max_int(a as Int, b as Int) as Int
  if a > b then
    return a.
  end
  return b.
end

# Draws only the tiles inside a world rectangle.
function draw_view(map as Tilemap, view_x as Num, view_y as Num, view_width as Num, view_height as Num) as Void
  if map.tile_width <= 0.0 or map.tile_height <= 0.0 then
    return.
  end
  let first_x be max_int(Math.floor((view_x - map.x) / map.tile_width), 0).
  let first_y be max_int(Math.floor((view_y - map.y) / map.tile_height), 0).
  let last_x be min_int(Math.floor((view_x + view_width - map.x - 0.001) / map.tile_width), map.width_tiles - 1).
  let last_y be min_int(Math.floor((view_y + view_height - map.y - 0.001) / map.tile_height), map.height_tiles - 1).
  for tile_y from first_y to last_y do
    for tile_x from first_x to last_x do
      draw_tile(map, tile_x, tile_y).
    end
  end
end

function draw(map as Tilemap) as Void
  draw_view(map, map.x, map.y, to_num(map.width_tiles) * map.tile_width, to_num(map.height_tiles) * map.tile_height).
end
