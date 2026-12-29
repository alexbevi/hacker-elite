-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, requested, ...)
  for _, adapter in ipairs({ ... }) do
    if adapter == requested or (requested == "password" and adapter == "userid") then
      return adapter
    end
  end
  return ""
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
