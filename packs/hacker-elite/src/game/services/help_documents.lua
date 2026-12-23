-- SPDX-License-Identifier: GPL-3.0-or-later

local documents = {
  ["getting-started.tools"] = true,
  ["getting-started.connection"] = true,
  ["getting-started.passwords"] = true,
  ["getting-started.files"] = true,
  ["getting-started.tracks"] = true,
  ["getting-started.missions"] = true
}

local function lookup(id, field)
  if not documents[id] then return "" end

  local prefix = "hacker-elite:remote.help." .. id
  if field == "subject" then return prefix .. ".subtitle" end
  if field == "body" then return prefix .. ".body" end
  error("Unknown document field")
end

return {lookup = lookup}
