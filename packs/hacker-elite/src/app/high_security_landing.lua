-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, ...)
  for _, landing in ipairs({ ... }) do
    if landing == "resume-lan" or landing == "administration" or landing == "main-menu" then
      return landing
    end
  end
  error("Missing a default high-security destination")
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
