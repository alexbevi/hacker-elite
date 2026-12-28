-- SPDX-License-Identifier: GPL-3.0-or-later

local priority = {
  "file-copier", "file-deleter", "defrag", "decrypter",
  "log-deleter", "log-undeleter", "log-modifier",
  "voice-analyser", "ip-lookup", "agent-directory", "revelation-tracker",
  "trace-tracker", "motion-sensor", "self-destruct", "security-bypass",
  "progress-tool", "decypher", "password-breaker", "tutorial",
}

local function select_presenter(_, _, _, ...)
  local offered = {}
  for _, name in ipairs({...}) do
    offered[name] = true
  end
  for _, name in ipairs(priority) do
    if offered[name] then return name end
  end
  return ""
end

return { select = select_presenter }
