-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  for _, provider in ipairs({
    "growth-error",
    "growth-duplicate-order",
    "growth-invalid-traversal",
    "growth-advance-duplicate",
    "growth-advance-incomplete",
    "growth-index-duplicate",
    "growth-handler-partial",
    "growth-handler-partial-named",
    "growth-handler-premature-rng",
    "growth-handler-no-rng",
    "growth-handler-invalid-cadence",
    "growth-flow-partial",
    "growth-flow-failed",
    "growth-routing-denied",
    "growth-missing-active-month",
    "growth-unquoted-active-month",
  }) do
    assert(not host.prepare(provider), provider .. " accepted invalid growth")
    assert(host.unchanged(), provider .. " changed companies, RNG, or the saved queue")
  end
  return nil
end

return {run = run}
