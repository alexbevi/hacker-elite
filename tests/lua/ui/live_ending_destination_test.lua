-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("live_outcome_selects_interstitial", "hacker-elite:live-ending-destination", "")
  return nil
end

local function live_outcome_selects_interstitial()
  assert(host.live_ending_destination("fatal", "hacker-elite:seizure.disavowed.reason") == "ending")
  assert(host.live_ending_destination("fatal", "hacker-elite:plot.revelation-victory.ending") == "ending")
  assert(host.live_ending_destination("gateway-loss", "") == "gateway.loss")
  return nil
end

return { cases = cases, live_outcome_selects_interstitial = live_outcome_selects_interstitial }
