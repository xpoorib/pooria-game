# Sound: short effects (WAV, OGG, MP3, FLAC, QOA) and generated tones.
# The same sound can play several times at once.

type Sound { id as Int }

native sound_load(path as Text) as Int.
native sound_tone(wave as Text, start_hz as Num, end_hz as Num, seconds as Num) as Int.
native sound_play(sound as Sound) as Void.
native sound_play_with(sound as Sound, volume as Num, pitch as Num, pan as Num) as Void.
native sound_play_at(sound as Sound, x as Num, y as Num, z as Num, volume as Num) as Void.
native sound_stop(sound as Sound) as Void.
native sound_is_playing(sound as Sound) as Bool.
native sound_volume(sound as Sound, volume as Num) as Void.
native sound_unload(sound as Sound) as Void.

function load(path as Text) as Sound
  return Sound { id: sound_load(path) }.
end

# A retro effect without a file. wave: "square", "sine", "triangle", "saw" or
# "noise"; the pitch slides from start_hz to end_hz.
function tone(wave as Text, start_hz as Num, end_hz as Num, seconds as Num) as Sound
  return Sound { id: sound_tone(wave, start_hz, end_hz, seconds) }.
end

function play(sound as Sound) as Void
  sound_play(sound).
end

# volume 1.0 is normal, pitch 1.0 is normal, pan -1.0 is left and 1.0 right.
function play_with(sound as Sound, volume as Num, pitch as Num, pan as Num) as Void
  sound_play_with(sound, volume, pitch, pan).
end

# Louder and panned towards its position; see Audio.listener.
function play_at(sound as Sound, x as Num, y as Num) as Void
  sound_play_at(sound, x, y, 0.0, 1.0).
end

function play_at_3d(sound as Sound, x as Num, y as Num, z as Num) as Void
  sound_play_at(sound, x, y, z, 1.0).
end

function stop(sound as Sound) as Void
  sound_stop(sound).
end

function is_playing(sound as Sound) as Bool
  return sound_is_playing(sound).
end

function volume(sound as Sound, amount as Num) as Void
  sound_volume(sound, amount).
end

function unload(sound as Sound) as Void
  sound_unload(sound).
end
