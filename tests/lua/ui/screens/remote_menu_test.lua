-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-menu"
  host.test("services", target, "")
  host.test("administration", target, "")
  host.test("replacement", target, "shortcuts")
  host.test("child_visibility", "hacker-elite:remote-menu-child-eligibility", "")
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

local function child_visibility()
  local routes = host.step_menu_child_routes
  assert(routes("internal", false, "help.read", "help.read", "news.read", "host.admin", "administration-cypher")
         == "help.read news.read host.admin administration-cypher")
  assert(routes("academic", false, "records.read", "files.list", "console.open", "records.read", "logs.read")
         == "records.read logs.read")
  assert(routes("test", false, "files.list", "files.list", "logs.read", "console.open", "stocks.browse")
         == "files.list logs.read console.open")
  assert(routes("stock-market", false, "stocks.browse", "files.list", "links.list", "administration-menu", "stocks.browse")
         == "administration-menu stocks.browse")
  assert(routes("company", true, "console.open", "administration-menu", "security", "logs.read", "console.open")
         == "security logs.read console.open")
  assert(routes("lan-main-server", false, "files.list", "console.open", "records.read", "files.list", "logs.read")
         == "console.open files.list logs.read")
  return nil
end

return {
  cases = cases, services = services, administration = administration, replacement = replacement,
  child_visibility = child_visibility,
}
