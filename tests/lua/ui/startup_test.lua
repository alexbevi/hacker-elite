-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("destination", "hacker-elite:entry", "")
  host.test("published", "hacker-elite:entry", "")
  host.test("replacement", "hacker-elite:entry", "arrival")
  return nil
end

local function decision(kind, key)
  return host.event("startup", kind, key, 0, 0, false)
end

local function destination()
  assert(decision("roster", "empty") == "onboarding.connect")
  assert(decision("roster", "populated") == "login")
  assert(decision("saved", "first-time") == "onboarding.connect")
  assert(decision("saved", "returning") == "login")
  assert(decision("saved", "empty") == "")
  return nil
end

local function published()
  assert(decision("published", "new-user") == "first-time")
  for _, event in ipairs({"login", "resume", "gateway-connected", "gateway-booted", "logoff"}) do
    assert(decision("published", event) == "returning")
  end
  assert(decision("published", "unknown") == "")
  return nil
end

local function replacement()
  assert(decision("roster", "empty") == "login")
  assert(decision("saved", "returning") == "onboarding.connect")
  assert(decision("published", "login") == "first-time")
  assert(decision("published", "new-user") == "returning")
  return nil
end

return { cases = cases, destination = destination, published = published, replacement = replacement }
