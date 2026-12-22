# Assets: files that ship with the game, from the assets folder while
# developing and from the game pack in an exported game.

use Strings.
use Conversion.
use Collections.

native asset_exists(path as Text) as Bool.
native asset_text(path as Text) as Text.

function exists(path as Text) as Bool
  return asset_exists(path).
end

# Reads a whole text file. Raises an error when it cannot be read.
function text(path as Text) as Text
  return asset_text(path).
end

# Reads a text file as a list of lines.
function lines(path as Text) as List[Text]
  let parts be Strings.split(asset_text(path), "\n").
  let out as List[Text] be [].
  for part in parts do
    let line be Conversion.expect_text(part).
    if Strings.ends_with(line, "\r") then
      set line to Strings.slice(line, 0, Strings.length(line) - 1).
    end
    if line != "" or len(out) + 1 < len(parts) then
      Collections.push(out, line).
    end
  end
  return out.
end
