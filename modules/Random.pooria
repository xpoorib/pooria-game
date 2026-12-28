# Random: numbers, choices and shuffling.

native random_num(low as Num, high as Num) as Num.
native random_int(low as Int, high as Int) as Int.
native random_seed(seed as Int) as Void.

# A whole number from low to high, both included.
function between(low as Int, high as Int) as Int
  return random_int(low, high).
end

# A number from low up to, but not including, high.
function num(low as Num, high as Num) as Num
  return random_num(low, high).
end

# True with the given probability (0.0 to 1.0).
function chance(probability as Num) as Bool
  return random_num(0.0, 1.0) < probability.
end

function pick[T](items as List[T]) as T
  return items[random_int(0, len(items) - 1)].
end

# Mixes the order of a list in place.
function shuffle[T](items as List[T]) as Void
  for i from len(items) - 1 to 1 by -1 do
    let j be random_int(0, i).
    let held be items[i].
    set items[i] to items[j].
    set items[j] to held.
  end
end

# The same seed gives the same numbers again.
function seed(value as Int) as Void
  random_seed(value).
end
