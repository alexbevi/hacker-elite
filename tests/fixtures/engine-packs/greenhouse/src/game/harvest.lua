-- SPDX-License-Identifier: GPL-3.0-or-later
local function migrate(previous)
  assert(previous == 1)
  host.set_integer("yield", 0)
  return nil
end

local function validate()
  return host.integer("yield") >= 0 and host.text("crop") == "bean"
end

local function accepts(name, crop)
  return (name == "water" or name == "grow" or name == "pick") and crop == host.text("crop")
end

local function dispatch(name, crop, deadline, now)
  assert(accepts(name, crop) and deadline < now)
  if name == "water" then
    host.set_integer("height", 2)
  elseif name == "grow" then
    assert(host.integer("height") == 2)
    host.set_integer("height", 6)
    host.schedule("pick", crop, now)
  else
    host.set_integer("yield", host.integer("height"))
  end
  return nil
end

local function command(name)
  assert(name == "prune")
  host.set_integer("height", 1)
  return nil
end

return { migrate = migrate, validate = validate, command = command, accepts = accepts, dispatch = dispatch }
