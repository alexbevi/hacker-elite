-- SPDX-License-Identifier: GPL-3.0-or-later

local function unchanged(context)
  assert(host.world_unchanged() and host.save_unchanged(), context .. " published a rejected batch")
end

local function replay(provider, expected)
  host.replay(provider)
  assert(host.proximity() == expected, provider .. " lost a warning or applied it out of order")
  assert(not host.terminal() and host.speed() == 1, provider .. " ignored the selected outcome")
  assert(host.pending_unchanged() and host.mail_unchanged() and host.random_unchanged() and host.save_unchanged(),
         provider .. " changed unrelated state or consumed a pending event")
end

local function run()
  for _, provider in ipairs({"seizure-selector-staged", "seizure-selector-legacy", "seizure-handler-selected"}) do
    replay(provider, 0x7fffffff + 10 - 0x100000000)
  end
  replay("seizure-proximity-selected", 20)
  replay("seizure-proximity-legacy", 20)
  replay("seizure-subject-selected", 0x7fffffff + 4 - 0x100000000)
  replay("seizure-subject-authored", 0x7fffffff + 4 - 0x100000000)

  assert(host.prepare("seizure-subject-invalid", "") == "script-error")
  unchanged("Invalid subject provider")
  assert(host.prepare("seizure-handler-legacy", "missing-subject") ~= "",
         "A terminal seizure accepted a missing subject")
  unchanged("Missing resolution subject")

  for _, provider in ipairs({
    "seizure-handler-mismatch", "seizure-handler-duplicate", "clock-invalid",
    "seizure-proximity-invalid", "seizure-subject-foreign",
    "seizure-selector-error", "seizure-handler-invalid-selector", "legacy-effect-missing", "legacy-effect-wrong", "legacy-effect-late",
  }) do
    assert(host.prepare(provider, "") ~= "", provider .. " produced an invalid candidate")
    unchanged(provider)
  end

  local warning = "seizure-proximity-incomplete"
  assert(host.prepare(warning, "") == "host-error", "A warning returned without applying its increment")
  unchanged(warning)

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
