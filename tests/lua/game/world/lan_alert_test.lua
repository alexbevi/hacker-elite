-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.lan-alert"
  host.test("wake_nodes", target, "")
  host.test("announcements", target, "")
  return nil
end

local function wake_nodes()
  for _, node in ipairs({"main-server", "log-server", "file-server"}) do
    host.expect_three_flags("stage_alert", true, false, false)
    host.run(node, "dormant", false)
  end
  for _, node in ipairs({"router", "hub", "lock", "terminal", ""}) do
    host.expect_three_flags("stage_alert", false, false, false)
    host.run(node, "dormant", false)
  end
  return nil
end

local function announcements()
  host.stub_flag("owns_upgrade", "HUD_LANView", true)
  host.expect_three_flags("stage_alert", true, true, true)
  host.run("main-server", "alert", false)
  host.expect_three_flags("stage_alert", true, false, true)
  host.run("main-server", "following", true)
  host.expect_three_flags("stage_alert", false, true, true)
  host.run("", "alert", false)

  host.stub_flag("owns_upgrade", "HUD_LANView", false)
  host.expect_three_flags("stage_alert", false, true, false)
  host.run("", "alert", false)
  return nil
end

return { cases = cases, wake_nodes = wake_nodes, announcements = announcements }
