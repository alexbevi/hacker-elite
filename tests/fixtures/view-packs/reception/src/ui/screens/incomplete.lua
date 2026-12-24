-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "incomplete"
end

local function compose()
  host.region("gap", 0, 0, 1023, 768, "", "")
  return "form"
end

return { open = open, handle = open, compose = compose }
