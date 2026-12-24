-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("destinations", "hacker-elite:topic-index", "")
  return nil
end

local function destinations()
  local state = host.open()
  for site, action in pairs({
    introversion = "field-teams", andromeda = "directory",
    protovision = "hints", ["plot-personal"] = "mail",
  }) do
    assert(host.resolve(state, action, false, site) == state)
    assert(host.command() == "topic" and host.argument() == action)
    local foreign = site == "introversion" and "charter" or "overview"
    assert(host.resolve(state, foreign, true, site) == "" and host.command() == "")
  end
  return nil
end

return { cases = cases, destinations = destinations }
