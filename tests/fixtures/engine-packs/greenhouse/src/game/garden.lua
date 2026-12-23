-- SPDX-License-Identifier: GPL-3.0-or-later
local function migrate(previous, now)
  assert(previous == 0 and now == 0)
  host.set_integer("height", 0)
  return nil
end

local function validate()
  assert(not host.rect and not host.set_integer)
  return host.integer("height") >= 0
end

local function command(name, seed, now)
  assert(name == "plant" and seed == "bean" and not host.has("crop"))
  host.set_text("crop", seed)
  host.set_integer("height", 1)
  host.schedule("water", seed, now + 1)
  host.schedule("grow", seed, now + 1)
  return nil
end

local function accepts(name, crop)
  return (name == "water" or name == "grow") and crop == host.text("crop")
end

local function dispatch(name, crop, deadline, now)
  assert(deadline < now and accepts(name, crop))
  if name == "water" then
    host.set_integer("height", host.integer("height") + 1)
  else
    assert(host.integer("height") == 2)
    host.set_integer("height", 3)
  end
  return nil
end

return { migrate = migrate, validate = validate, command = command, accepts = accepts, dispatch = dispatch }
