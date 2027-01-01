-- SPDX-License-Identifier: GPL-3.0-or-later

local function unchanged(provider)
  assert(host.world_unchanged() and host.save_unchanged(), provider .. " published before commit")
end

local function run()
  for _, provider in ipairs({"changed-subject", "wrong-warning-phase", "missing-rule", "compat-warning-error",
                             "missing-admin-factory"}) do
    assert(not host.prepare(provider, false), provider .. " produced an invalid candidate")
    unchanged(provider)
  end

  assert(not host.prepare("legacy-event", true), "An event alias resolved the saved legal warning")
  unchanged("renamed warning")

  assert(host.prepare("legacy-event", false))
  assert(host.status() == 1 and host.news_count() == 1, "Legacy warning handler lost due legal effects")
  unchanged("legacy warning")

  assert(host.prepare("default", false))
  assert(host.status() == 1 and host.player_status() == 17 and host.news_count() == 1)
  assert(host.news_subject() == "Saved owner é" and host.retained_queue())
  assert(host.births() == 1 and host.administrator() ~= "Saved owner é")
  unchanged("default subject")

  assert(host.prepare("admin-factory", false))
  assert(host.status() == 1 and host.news_count() == 1 and host.retained_queue())
  assert(host.births() == 1 and host.administrator() == "Fallback Lua",
         "Saved arrest did not use the administrator's named factory")
  unchanged("replacement administrator factory")

  assert(host.prepare("player-subject", false))
  assert(host.status() == 0 and host.player_status() == 1 and host.news_count() == 1)
  assert(host.news_subject() == "PLAYER" and host.retained_queue())
  unchanged("replacement subject")
  return nil
end

return {run = run}
