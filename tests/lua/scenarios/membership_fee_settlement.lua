-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  for _, provider in ipairs({
    "membership-split-error",
    "membership-balance-overflow",
    "membership-balance-player",
    "membership-balance-duplicate",
    "membership-balance-mixed",
    "membership-late-order",
    "membership-traversal-duplicate",
    "membership-traversal-short",
    "membership-index-duplicate",
    "membership-direct-duplicate",
    "membership-partial-event",
    "membership-partial-account-effects",
    "membership-mixed-account-effects",
    "membership-flow-incomplete",
    "membership-flow-failed",
  }) do
    assert(not host.prepare(provider), provider .. " accepted invalid settlement")
    assert(host.unchanged(), provider .. " changed live state or the saved queue")
  end
  return nil
end

return {run = run}
