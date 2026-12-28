-- SPDX-License-Identifier: GPL-3.0-or-later
local response = {
  ["voice-analyser"] = "deliver",
  ["file-copier"] = "deliver",
  ["decrypter"] = "deliver",
  ["file-deleter"] = "deliver",
  tutorial = "complete",
  ["password-breaker"] = "complete",
  ["trace-tracker"] = "complete",
  decypher = "complete",
  ["log-deleter"] = "complete",
  ["security-disabler"] = "complete",
}

local function choose(task)
  return response[task] or "reject"
end

return {choose = choose}
