-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose()
  for _, role in ipairs({"title", "close"}) do
    host.label_fill(role, "normal", 0x26354c)
    host.label_fill(role, "hover", 0x263573)
    host.label_fill(role, "pressed", 0x263573)
    host.label_offset(role, 0, 9)
  end
  return "label-style"
end

return {open = empty, handle = empty, compose = compose}
