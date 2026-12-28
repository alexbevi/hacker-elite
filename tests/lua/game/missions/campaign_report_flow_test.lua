-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.campaign-report-flow"
  host.test("handled_contact", target, "")
  host.test("deferred_contact", target, "")
  host.test("ordinary_fallthrough", target, "")
  return nil
end

local function handled_contact()
  host.stub_text("campaign_contact", "handled")
  assert(host.run())
  return nil
end

local function deferred_contact()
  host.stub_text("campaign_contact", "retain")
  assert(not host.run())
  return nil
end

local function ordinary_fallthrough()
  host.stub_text("campaign_contact", "ordinary")
  host.expect_call("settle_ordinary")
  assert(host.run())
  return nil
end

return {
  cases = cases,
  handled_contact = handled_contact,
  deferred_contact = deferred_contact,
  ordinary_fallthrough = ordinary_fallthrough,
}
