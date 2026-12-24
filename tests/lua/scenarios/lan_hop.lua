-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function stage_at_hub()
  click("lansystem 7")
  assert(host.lan_path() == "3,7" and host.lan_node() == 3)
end

local function expect_blocked(node)
  click(node)
  assert(host.lan_path() == "3,7" and host.lan_node() == 3, node)
end

local function default()
  click("hud_lanview")
  stage_at_hub()
  expect_blocked("lansystem 25")
  expect_blocked("lansystem 24")
  return nil
end

local function custom()
  click("hud_lanview")
  click("lansystem 24")
  assert(host.lan_path() == "3", "LAN hop bypassed adjacency")
  stage_at_hub()
  expect_blocked("lansystem 25")
  click("lansystem 24")
  assert(host.lan_path() == "3,7,24" and host.lan_node() == 3)
  return nil
end

local function provider_error()
  click("hud_lanview")
  stage_at_hub()
  expect_blocked("lansystem 24")
  host.tick(1)
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "LAN view action failed"), diagnostic)
  return nil
end

return {default = default, custom = custom, error = provider_error}
