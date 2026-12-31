-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.sweep_matches(), "The tied sweeps changed the reset outcome or RNG")
  assert(host.queue_matches(), "The tied successors changed order, identity or cadence")
  assert(host.save_round_trip(), "The sweep or its successors changed after save and decode")
  assert(host.checkpoint_unchanged(), "Publishing the sweep wrote the checkpoint")

  for _, provider in ipairs({
    "reset-handler-error",
    "reset-handler-incomplete",
    "reset-handler-selected-failure",
    "reset-compat-bad-cadence",
    "reset-compat-flow-incomplete",
    "reset-compat-flow-failed",
    "reset-handler-registered",
  }) do
    assert(host.reject_without_publication(provider), provider .. " published a rejected sweep")
  end
  return nil
end

return {run = run}
