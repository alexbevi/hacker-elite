-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("live_outcome_selects_interstitial", "hacker-elite:live-ending-destination", "")
  host.test("recovery_controls_follow_eligibility", "hacker-elite:live-ending-recovery", "")
  return nil
end

local function live_outcome_selects_interstitial()
  assert(host.live_ending_destination("fatal", "hacker-elite:seizure.disavowed.reason") == "ending")
  assert(host.live_ending_destination("fatal", "hacker-elite:plot.revelation-victory.ending") == "ending")
  assert(host.live_ending_destination("gateway-loss", "") == "gateway.loss")
  return nil
end

local function recovery_controls_follow_eligibility()
  assert(host.step_text("handle", "ending", "eligible") == "show")
  assert(host.step_text("handle", "gateway.loss", "unavailable") == "hide")
  return nil
end

return {
  cases = cases,
  live_outcome_selects_interstitial = live_outcome_selects_interstitial,
  recovery_controls_follow_eligibility = recovery_controls_follow_eligibility,
}
