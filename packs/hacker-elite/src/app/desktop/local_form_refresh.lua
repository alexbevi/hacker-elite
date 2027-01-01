-- SPDX-License-Identifier: GPL-3.0-or-later

local phases = {
  finance = "before-layout",
  inspection = "before-layout",
  ["connection-analysis"] = "after-layout",
  notification = "after-layout",
  composer = "after-layout",
  memory = "after-layout-running",
  registered = "after-remote",
}

local function phase(kind)
  return phases[kind] or ""
end

return { phase = phase }
