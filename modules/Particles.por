# Particles: bursts and continuous emitters of simple coloured dots.

use Math.
use Draw.
use Color.
use Random.
use Collections.

type Particle {
  x as Num,
  y as Num,
  vx as Num,
  vy as Num,
  life as Num,
  max_life as Num,
  size as Num,
  color as Int
}

type Particles {
  items as List[Particle],
  gravity as Num,
  drag as Num,
  rate as Num,
  accumulator as Num,
  max as Int,
  origin_x as Num,
  origin_y as Num,
  color as Int,
  size as Num,
  life as Num
}

function make(gravity as Num, drag as Num, rate as Num, max_particles as Int) as Particles
  return Particles {
    items: [],
    gravity: gravity,
    drag: drag,
    rate: rate,
    accumulator: 0.0,
    max: max_particles,
    origin_x: 0.0,
    origin_y: 0.0,
    color: 0xFFFFFFFF,
    size: 3.0,
    life: 0.8
  }.
end

function set_emitter(system as Particles, x as Num, y as Num, color as Int, size as Num, life as Num) as Void
  set system.origin_x to x.
  set system.origin_y to y.
  set system.color to color.
  set system.size to size.
  set system.life to life.
end

function emit(system as Particles, x as Num, y as Num, vx as Num, vy as Num, life as Num, size as Num, color as Int) as Void
  if len(system.items) >= system.max then
    return.
  end
  Collections.push(system.items, Particle { x: x, y: y, vx: vx, vy: vy, life: life, max_life: life, size: size, color: color }).
end

# A burst of particles flying outwards from (x, y).
function burst(system as Particles, x as Num, y as Num, count as Int, speed as Num, life as Num, size as Num, color as Int) as Void
  for i from 1 to count do
    let angle be Random.num(0.0, Math.PI * 2.0).
    let velocity be speed * Random.num(0.3, 1.0).
    emit(system, x, y, Math.cos(angle) * velocity, Math.sin(angle) * velocity, life * Random.num(0.5, 1.0), size, color).
  end
end

function update(system as Particles, seconds as Num) as Void
  set system.accumulator to system.accumulator + system.rate * seconds.
  while system.accumulator >= 1.0 do
    set system.accumulator to system.accumulator - 1.0.
    emit(system, system.origin_x + Random.num(-2.0, 2.0), system.origin_y + Random.num(-2.0, 2.0),
         Random.num(-15.0, 15.0), Random.num(-25.0, 0.0), system.life, system.size, system.color).
  end
  let keep be 1.0 - system.drag * seconds.
  let factor be Math.max(keep, 0.0).
  let i be len(system.items) - 1.
  while i >= 0 do
    let particle be system.items[i].
    set particle.life to particle.life - seconds.
    if particle.life <= 0.0 then
      Collections.remove_at(system.items, i).
    else
      set particle.vy to particle.vy + system.gravity * seconds.
      set particle.vx to particle.vx * factor.
      set particle.vy to particle.vy * factor.
      set particle.x to particle.x + particle.vx * seconds.
      set particle.y to particle.y + particle.vy * seconds.
    end
    set i to i - 1.
  end
end

function draw(system as Particles) as Void
  for particle in system.items do
    let amount be Math.clamp(particle.life / particle.max_life, 0.0, 1.0).
    Draw.circle(particle.x, particle.y, particle.size * (0.35 + 0.65 * amount), Color.fade(particle.color, amount)).
  end
end

function clear(system as Particles) as Void
  while len(system.items) > 0 do
    Collections.pop(system.items).
  end
end

function count(system as Particles) as Int
  return len(system.items).
end
