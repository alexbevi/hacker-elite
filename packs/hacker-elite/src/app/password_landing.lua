-- SPDX-License-Identifier: GPL-3.0-or-later

local landings = {
  standalone = "administration",
  topics = "topic-index",
  challenge = "challenges",
  ["lan-log-server"] = "logs",
  ["lan-node"] = "resume-lan",
}

local function handle(site, scope)
  if site == "internic" and scope == "standalone" then return "internic.public-admin" end
  local landing = landings[scope]
  assert(landing, "Unknown password grant scope")
  return landing
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
