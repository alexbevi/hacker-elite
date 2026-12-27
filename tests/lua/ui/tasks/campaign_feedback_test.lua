-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:campaign-task-feedback"
  host.test("release", target, "")
  host.test("faith", target, "")
  return nil
end

local function release()
  host.expect_string_integer("play", "revelation.wav", 25)
  assert(host.layout("handle", "revelation-release") == "revelation-release")
  return nil
end

local function faith()
  host.expect_string_integer("play", "faith.wav", 25)
  assert(host.layout("handle", "faith-waiting") == "faith-waiting")
  for _, outcome in ipairs({
    {event = "faith-absent", key = "hacker-elite:faith.ui.no-revelation"},
    {event = "faith-purged", key = "hacker-elite:faith.ui.purged"},
  }) do
    host.expect_string_integer("play", "faith.wav", 25)
    host.expect_strings("notice", "hacker-elite:faith.ui.title", outcome.key)
    assert(host.layout("handle", outcome.event) == outcome.event)
  end
  return nil
end

return {cases = cases, release = release, faith = faith}
