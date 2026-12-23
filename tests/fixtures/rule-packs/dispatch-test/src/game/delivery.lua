-- SPDX-License-Identifier: GPL-3.0-or-later

local function migrate(previous, now)
  if previous == 0 then
    host.set_integer("received", 0)
    host.schedule("deliver", "parcel", now + 60)
  else
    assert(previous == 1)
    host.set_integer("received", host.integer("count"))
    host.remove("count")
  end
  host.set_text("status", "waiting")
  return nil
end

local function validate()
  if host.has("count") then return false end
  local count = host.integer("received")
  local status = host.text("status")
  return (count == 0 and status == "waiting") or (count == 1 and status == "delivered")
end

local function accepts(name, payload)
  return name == "deliver" and payload == "parcel"
end

local function dispatch(name, payload, deadline, now)
  assert(accepts(name, payload) and deadline < now)
  host.set_integer("received", host.integer("received") + 1)
  host.set_text("status", "delivered")
  return nil
end

return { migrate = migrate, validate = validate, accepts = accepts, dispatch = dispatch }
