-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("lan", "hacker-elite:progress-panel-caption-requirements", "")
  host.test("disablers", "hacker-elite:progress-panel-caption-requirements", "")
  host.test("decypher", "hacker-elite:progress-panel-caption-requirements", "")
  return nil
end

local function expect(program, phases)
  for _, phase in ipairs(phases) do host.expect_text("require_caption", phase) end
  assert(host.layout("compose", program) == "caption-requirements")
end

local function lan()
  for _, program in ipairs({"LAN_Scan", "LAN_Probe", "LAN_Spoof", "LAN_Force"}) do
    expect(program, {"scanning", "links", "finished", "failed", "unavailable"})
  end
  return nil
end

local function disablers()
  expect("Proxy_Disable", {"success", "failed"})
  expect("Firewall_Disable", {"success", "failed"})
  return nil
end

local function decypher()
  expect("Decypher", {"working"})
  return nil
end

return { cases = cases, lan = lan, disablers = disablers, decypher = decypher }
