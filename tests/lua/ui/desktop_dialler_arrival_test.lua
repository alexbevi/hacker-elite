-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-dialler-arrival"
  host.test("available", target, "")
  host.test("unavailable", target, "")
  return nil
end

local function available()
  assert(host.dialler_arrival("map", true) == "connect")
  assert(host.dialler_arrival("saved-link", true) == "connect")
  assert(host.dialler_arrival("account", true) == "account")
  return nil
end

local function unavailable()
  for _, source in ipairs({"map", "saved-link", "account"}) do
    host.expect_strings("notice", "hacker-elite:desktop.destination.unavailable.title",
                        "hacker-elite:desktop.destination.unavailable.body")
    assert(host.dialler_arrival(source, false) == "notice")
  end
  return nil
end

return {cases = cases, available = available, unavailable = unavailable}
