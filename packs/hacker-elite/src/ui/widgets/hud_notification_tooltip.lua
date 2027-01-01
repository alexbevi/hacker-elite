-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(kind, hover, fallback)
  if hover == "" then return host.format(fallback) end
  if hover == "description" then return host.value("description") end
  if kind == "message" then
    host.string_arg("subject", host.value("subject"))
    host.string_arg("sender", host.value("sender"))
  end
  return host.format(hover)
end

return { compose = compose }
