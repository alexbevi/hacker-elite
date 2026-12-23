-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-menu"
  host.test("services", target, "")
  host.test("administration", target, "")
  host.test("replacement", target, "shortcuts")
  return nil
end

local function select_operation(state, action, operation)
  assert(host.handle(state, action, true) == state)
  assert(host.command() == "select" and host.argument() == operation)
end

local function services()
  local state = host.open()
  select_operation(state, "news", "news.read")
  select_operation(state, "missions", "missions.list")
  select_operation(state, "software", "software.purchase")
  select_operation(state, "hardware", "hardware.purchase")
  select_operation(state, "gateway", "gateway.exchange")
  select_operation(state, "rankings", "rankings.read")
  select_operation(state, "help", "help.read")
  select_operation(state, "versions", "campaign.versions.read")
  for _, action in ipairs({"escape", "return", "News Server", "11"}) do
    assert(host.handle(state, action, true) == "" and host.command() == "")
  end
  return nil
end

local function administration()
  local state = host.open()
  select_operation(state, "admin", "host.admin")
  select_operation(state, "security", "host.admin")
  select_operation(state, "files", "files.list")
  select_operation(state, "logs", "logs.read")
  select_operation(state, "console", "console.open")
  assert(host.handle(state, "exit", false) == state)
  assert(host.command() == "close" and host.argument() == "")
  return nil
end

local function replacement()
  local state = host.open()
  select_operation(state, "read", "news.read")
  assert(host.handle(state, "news", true) == "" and host.command() == "")
  return nil
end

return { cases = cases, services = services, administration = administration, replacement = replacement }
