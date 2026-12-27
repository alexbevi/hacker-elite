-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("arrest_warning", "hacker-elite:events.arrest-warning", "")
  host.test("arrest", "hacker-elite:events.arrest", "")
  host.test("federal_warning", "hacker-elite:events.shot-by-feds-warning", "")
  host.test("federal_outcome", "hacker-elite:events.shot-by-feds", "")
  return nil
end

local function dispatch(kind, subject, operation)
  host.stub_text("legal_event_kind", kind)
  host.stub_text("legal_subject", subject)
  host.expect_string(operation, subject)
  host.dispatch("v1", 10, 11)
  return nil
end

local function arrest_warning()
  return dispatch("arrest-warning", "Captured warning", "warn_person_legal")
end

local function arrest()
  return dispatch("arrest", "Captured person", "resolve_person_legal")
end

local function federal_warning()
  return dispatch("shot-by-feds-warning", "Captured warning", "warn_person_legal")
end

local function federal_outcome()
  return dispatch("shot-by-feds", "PLAYER", "resolve_person_legal")
end

return {
  cases = cases,
  arrest_warning = arrest_warning,
  arrest = arrest,
  federal_warning = federal_warning,
  federal_outcome = federal_outcome,
}
