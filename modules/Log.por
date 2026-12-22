# Log: messages for developers, written to the terminal (logcat on Android).

native log_write(level as Int, message as Text) as Void.
native log_level_set(level as Int) as Void.

function debug(message as Any) as Void
  log_write(0, to_text(message)).
end

function info(message as Any) as Void
  log_write(1, to_text(message)).
end

function warn(message as Any) as Void
  log_write(2, to_text(message)).
end

function error(message as Any) as Void
  log_write(3, to_text(message)).
end

# Hides less important messages: "debug", "info", "warn", "error" or "none".
function level(name as Text) as Void
  let index be 0.
  for known in ["debug", "info", "warn", "error", "none"] do
    if known == name then
      log_level_set(index).
      return.
    end
    set index to index + 1.
  end
  raise "unknown log level: " + name.
end
