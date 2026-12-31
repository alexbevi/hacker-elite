-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.plot-mail-routing"
  host.test("contact_available", target, "")
  host.test("reserved_without_contact", target, "")
  host.test("ordinary_without_contact", target, "")
  local scope = "hacker-elite:world.plot-reply-scope"
  host.test("ordered_replies_require_both_capabilities", scope, "")
  host.test("legacy_scope_keeps_reserved_reports", scope, "")
  host.test("labels_match_captured_objective", "hacker-elite:world.plot-reply-objective-scope", "")
  return nil
end

local function contact_available()
  assert(host.route("employer@example.net", true) == "campaign")
  return nil
end

local function reserved_without_contact()
  assert(host.route("internal@ARC.net", false) == "retain")
  assert(host.route("internal@Arunmor.net", false) == "retain")
  return nil
end

local function ordinary_without_contact()
  assert(host.route("employer@example.net", false) == "ordinary")
  return nil
end

local function ordered_replies_require_both_capabilities()
  assert(host.ordered(true, true))
  assert(not host.ordered(false, true))
  assert(not host.ordered(true, false))
  assert(not host.ordered(false, false))
  return nil
end

local function legacy_scope_keeps_reserved_reports()
  assert(host.legacy_claim(false, false) == "pass")
  assert(host.legacy_claim(false, true) == "retain")
  assert(host.legacy_claim(true, false) == "reply")
  assert(host.legacy_claim(true, true) == "reply-retain")
  return nil
end

local function labels_match_captured_objective()
  assert(host.scope(false, false, 0, 17) == "combined")
  assert(host.scope(true, false, 0, 17) == "contact")
  assert(host.scope(true, true, 17, 17) == "assignment")
  assert(host.scope(true, true, 17, 18) == "skip")
  return nil
end

return {
  cases = cases,
  labels_match_captured_objective = labels_match_captured_objective,
  ordered_replies_require_both_capabilities = ordered_replies_require_both_capabilities,
  legacy_scope_keeps_reserved_reports = legacy_scope_keeps_reserved_reports,
  contact_available = contact_available,
  reserved_without_contact = reserved_without_contact,
  ordinary_without_contact = ordinary_without_contact,
}
