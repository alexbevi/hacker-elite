-- SPDX-License-Identifier: GPL-3.0-or-later

local faith_notices = {
  ["faith-absent"] = "hacker-elite:faith.ui.no-revelation",
  ["faith-purged"] = "hacker-elite:faith.ui.purged",
}

local function handle(event)
  if event == "revelation-release" then
    host.play("revelation.wav", 25)
  else
    local notice = faith_notices[event]
    assert(event == "faith-waiting" or notice, "Unknown campaign task event")
    host.play("faith.wav", 25)
    if notice then host.notice("hacker-elite:faith.ui.title", notice) end
  end
  return event
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
