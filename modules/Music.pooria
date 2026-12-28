# Music: long pieces streamed from OGG, MP3, WAV, FLAC, QOA, XM or MOD files.
# Music repeats by default and keeps playing without further calls.

type Music { id as Int }

native music_load(path as Text) as Int.
native music_play(music as Music) as Void.
native music_stop(music as Music) as Void.
native music_pause(music as Music) as Void.
native music_resume(music as Music) as Void.
native music_is_playing(music as Music) as Bool.
native music_volume(music as Music, volume as Num) as Void.
native music_pitch(music as Music, pitch as Num) as Void.
native music_loop(music as Music, enabled as Bool) as Void.
native music_seek(music as Music, seconds as Num) as Void.
native music_length(music as Music) as Num.
native music_position(music as Music) as Num.
native music_fade(music as Music, target as Num, seconds as Num) as Void.
native music_unload(music as Music) as Void.

function load(path as Text) as Music
  return Music { id: music_load(path) }.
end

function play(music as Music) as Void
  music_play(music).
end

function stop(music as Music) as Void
  music_stop(music).
end

function pause(music as Music) as Void
  music_pause(music).
end

function resume(music as Music) as Void
  music_resume(music).
end

function is_playing(music as Music) as Bool
  return music_is_playing(music).
end

function volume(music as Music, amount as Num) as Void
  music_volume(music, amount).
end

function pitch(music as Music, amount as Num) as Void
  music_pitch(music, amount).
end

function repeat(music as Music, enabled as Bool) as Void
  music_loop(music, enabled).
end

function seek(music as Music, seconds as Num) as Void
  music_seek(music, seconds).
end

# Length and position in seconds.
function length(music as Music) as Num
  return music_length(music).
end

function position(music as Music) as Num
  return music_position(music).
end

# Fades out and stops.
function fade_out(music as Music, seconds as Num) as Void
  music_fade(music, 0.0, seconds).
end

# Starts silent and gets louder.
function fade_in(music as Music, seconds as Num) as Void
  music_play(music).
  music_fade(music, 0.0, 0.0).
  music_fade(music, 1.0, seconds).
end

function unload(music as Music) as Void
  music_unload(music).
end
