-- SPDX-License-Identifier: GPL-3.0-or-later

local function describe(program, tracer_installed, infection_version)
  if tracer_installed then return "tracer-installed" end
  if program ~= "faith" or infection_version < 0 then return "applied" end
  if infection_version == 0 then return "faith-succeeded" end
  return "faith-failed"
end

return { describe = describe }
