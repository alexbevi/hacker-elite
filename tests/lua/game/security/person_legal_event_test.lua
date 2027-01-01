-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("arrest_warning", "hacker-elite:events.arrest-warning", "")
  host.test("arrest", "hacker-elite:events.arrest", "")
  host.test("federal_warning", "hacker-elite:events.shot-by-feds-warning", "")
  host.test("federal_outcome", "hacker-elite:events.shot-by-feds", "")
  host.test("subject", "hacker-elite:world.person-legal-subject", "")
  return nil
end

local function subject()
  assert(host.is_player("PLAYER", "Agent"))
  assert(host.is_player("Agent", "Agent"))
  assert(not host.is_player("Player", "Agent"))
  assert(not host.is_player("Fixture Company", "Agent"))
  return nil
end

local function dispatch()
  host.expect_string("select_person_legal", "world.person-legal")
  host.dispatch("v1", 10, 11)
  assert(host.accepts("v1") and not host.accepts("v2"))
  return nil
end

return {
  cases = cases,
  arrest_warning = dispatch,
  arrest = dispatch,
  federal_warning = dispatch,
  federal_outcome = dispatch,
  subject = subject,
}
