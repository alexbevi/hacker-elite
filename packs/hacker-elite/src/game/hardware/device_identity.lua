-- SPDX-License-Identifier: GPL-3.0-or-later

local names = {
  ["motion-sensor"] = "Gateway Motion Sensor",
  ["self-destruct"] = "Gateway Self Destruct",
}

local function name(kind)
  local identity = names[kind]
  assert(identity, "Unknown gateway device kind")
  return identity
end

return {name = name}
