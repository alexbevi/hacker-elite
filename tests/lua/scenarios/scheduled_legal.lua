-- SPDX-License-Identifier: GPL-3.0-or-later

local function unchanged(provider)
  assert(host.world_unchanged() and host.save_unchanged(), provider .. " published before commit")
end

local function run()
  for _, provider in ipairs({"changed-subject", "wrong-warning-phase", "missing-rule", "compat-warning-error"}) do
    assert(not host.prepare(provider, false), provider .. " produced an invalid candidate")
    unchanged(provider)
  end

  assert(not host.prepare("legacy-event", true), "An event alias resolved the saved legal warning")
  unchanged("renamed warning")

  assert(host.prepare("legacy-event", false))
  assert(host.status() == 1 and host.news_count() == 1, "Legacy warning handler lost due legal effects")
  unchanged("legacy warning")
  return nil
end

return {run = run}
