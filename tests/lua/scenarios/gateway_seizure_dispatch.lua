-- SPDX-License-Identifier: GPL-3.0-or-later

local function unchanged(context)
  assert(host.world_unchanged() and host.save_unchanged(), context .. " published a rejected batch")
end

local function run()
  for _, provider in ipairs({
    "seizure-handler-mismatch", "seizure-handler-duplicate", "clock-invalid",
    "seizure-selector-error", "legacy-effect-missing", "legacy-effect-wrong", "legacy-effect-late",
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
