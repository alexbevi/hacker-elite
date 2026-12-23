-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:software.market"
  host.test("capacity", target, "")
  host.test("prerequisites", target, "")
  host.test("upgrades", target, "")
  return nil
end

local function check(offer, price, balance, fits, expected, owned)
  host.expect_integer("price", price)
  host.stub_flag("owns_upgrade", "HUD_ConnectionAnalysis", owned == "analysis")
  host.stub_flag("owns_upgrade", "HUD_LANView", owned == "lan")
  local result = host.quote(offer, 1, balance, fits, price)
  assert(result == expected, offer .. " expected " .. expected .. ", got " .. result)
end

local function capacity()
  check("password-breaker", 1500, 1500, true, "purchased")
  check("password-breaker", 1500, 0, false, "memory")
  check("password-breaker", 1500, 1499, true, "credits")
  return nil
end

local function prerequisites()
  for _, offer in ipairs({"firewall-bypass", "lan-probe"}) do
    check(offer, 3000, 0, false, "memory")
    check(offer, 3000, 0, true, "credits")
  end
  check("firewall-bypass", 3000, 3000, true, "connection-analysis")
  check("firewall-bypass", 3000, 3000, true, "purchased", "analysis")
  check("lan-probe", 15000, 15000, true, "lan-view")
  check("lan-probe", 15000, 15000, true, "purchased", "lan")
  return nil
end

local function upgrades()
  check("hud-lanview", 50000, 0, false, "memory")
  check("hud-lanview", 50000, 0, true, "credits")
  check("hud-lanview", 50000, 50000, false, "purchased")
  return nil
end

return { cases = cases, capacity = capacity, prerequisites = prerequisites, upgrades = upgrades }
