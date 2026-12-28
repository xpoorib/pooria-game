# Audio: overall volumes and the listener for positioned sounds.

native audio_available() as Bool.
native audio_volume(bus as Text, volume as Num) as Void.
native audio_volume_of(bus as Text) as Num.
native audio_listener(x as Num, y as Num, z as Num, angle as Num, range as Num) as Void.

# False when the computer has no sound device; games keep running silently.
function available() as Bool
  return audio_available().
end

# bus: "master", "sound" or "music"; volume from 0.0 to 1.0.
function volume(bus as Text, amount as Num) as Void
  audio_volume(bus, amount).
end

function volume_of(bus as Text) as Num
  return audio_volume_of(bus).
end

# Where Sound.play_at is heard from, and up to which distance.
function listener(x as Num, y as Num, range as Num) as Void
  audio_listener(x, y, 0.0, 0.0, range).
end

# angle: where the listener looks, in degrees around the y axis (0 = -z).
function listener_3d(x as Num, y as Num, z as Num, angle as Num, range as Num) as Void
  audio_listener(x, y, z, angle, range).
end
