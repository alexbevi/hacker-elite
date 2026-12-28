-- SPDX-License-Identifier: GPL-3.0-or-later
local response = {
  ["log-deleter"] = "deliver-and-trace",
  ["log-undeleter"] = "deliver-and-trace",
  ["log-modifier"] = "deliver",
}

local function choose(task)
  return response[task] or "complete"
end

return {choose = choose}
