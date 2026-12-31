-- SPDX-License-Identifier: GPL-3.0-or-later

local function unchanged(context)
  assert(host.world_unchanged() and host.save_unchanged(), context .. " published a rejected batch")
end

local function run()
  for _, provider in ipairs({"seizure-selector-staged", "seizure-selector-legacy", "seizure-handler-selected"}) do
    host.replay(provider)
    assert(host.proximity() == 0x7fffffff + 10 - 0x100000000, provider .. " lost a warning")
    assert(not host.terminal() and host.speed() == 1, provider .. " ignored the selected outcome")
    assert(host.pending_unchanged() and host.mail_unchanged() and host.random_unchanged() and host.save_unchanged(),
           provider .. " changed unrelated state or consumed a pending event")
  end

  for _, provider in ipairs({
    "seizure-handler-mismatch", "seizure-handler-duplicate", "clock-invalid",
    "seizure-selector-error", "seizure-handler-invalid-selector", "legacy-effect-missing", "legacy-effect-wrong", "legacy-effect-late",
  }) do
    assert(host.prepare(provider, "") ~= "", provider .. " produced an invalid candidate")
    unchanged(provider)
  end

  local incomplete = "seizure-handler-incomplete"
  assert(host.prepare(incomplete, "") == "host-error", "The incomplete handler must return before rejection")
  unchanged(incomplete)

  for _, stage in ipairs({"warning", "resolution"}) do
    assert(host.prepare("seizure-handler-legacy", stage) == "host-error",
           "A renamed " .. stage .. " accepted a seizure effect without the saved capture")
    unchanged(stage)
  end
  return nil
end

return {run = run}
