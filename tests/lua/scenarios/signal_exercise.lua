-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "protovision_simulation_"
local close = prefix .. "close"
local node = prefix .. "node "
local sound = "sounds/zap.wav"

local function edges()
  return host.rgb_pixels(192, 207, 1, 35, 0x72dbb0)
end

local function reload_grid(name)
  host.manifest(name)
  host.key("F5", false)
end

local function preview()
  host.pause(true)
  local saved = host.record()
  reload_grid("grid")
  assert(host.exists("custom-node") and not host.exists(close) and edges() == 2)
  assert(host.sounds(sound, -1) == 0)
  local current = host.control("custom-node")
  reload_grid("bad-grid")
  assert(host.modal() and host.contains(host.diagnostic(), "full-window input region"))
  host.dismiss()
  assert(host.control("custom-node") == current and edges() == 2)

  host.click("cancelled")
  assert(host.modal() and host.contains(host.diagnostic(), "Cancelled signal"))
  host.dismiss()
  assert(host.sounds(sound, -1) == 0 and host.rgb_pixels(322, 215, 1, 30, 0xff9900) == 0)
  host.click("wrong-route")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid exercise command"))
  host.dismiss()
  assert(host.connected() and host.record() == saved)

  host.click("custom-node")
  host.advance(100)
  assert(host.sounds(sound, 10) == 1 and host.rgb_pixels(322, 215, 1, 30, 0xff9900) == 1)
  reload_grid("original")
  assert(host.exists(close) and edges() == 2 and host.sounds(sound, -1) == 0)
  host.advance(500)
  assert(host.rgb_pixels(322, 215, 1, 30, 0xff9900) == 0)
  host.pause(false)
end

local function practice(name, saved)
  if name == "reopen" then
    local title = "alternate_exercise_title"
    local accepted = host.control(title)
    assert(host.caption(title) == "Signal exercise" and not host.exists(prefix .. "title"))
    host.key("F5", false)
    assert(host.diagnostic() == "" and host.control(title) == accepted, "Reload ran before the simulation")
    assert(host.caption(title) == "Signal exercise" and not host.exists(prefix .. "title"))
    assert(host.authorized() and host.record() == saved)
  else
    assert(host.caption(prefix .. "title") == "Signal exercise")
  end
  assert(host.rgb_pixels(64, 153, 896, 1, 0x2b4147) == 896)
  assert(host.rgb_pixels(512, 370, 1, 1, 0x417174) == 1)
  assert(edges() == 0)
  host.sounds(sound, -1)
  host.click(node .. 0)
  host.advance(220)
  host.click(node .. 0)
  host.advance(220)
  assert(host.sounds(sound, 25) == 2 and host.sounds(sound, -1) == 0 and edges() == 2)
  if name == "preview" then
    preview()
    host.advance(200)
    assert(edges() == 1)
    host.advance(250)
  else
    host.advance(1199 - 220)
    assert(edges() == 1)
    host.advance(1)
  end
  assert(edges() == 0)

  for i = 0, 7 do
    local id = node .. i
    assert(host.caption(id) == "Node " .. string.sub("ABCDEFGH", i + 1, i + 1))
    host.click(id)
  end
  assert(host.sounds(sound, 25) == 8)
  if name == "preview" then host.capture("protovision-simulation-entry") end
  host.key("Return", false)
  host.frames(2)
  assert(host.exists(close) and host.record() == saved)
end

local function failed_close(saved)
  host.activate(close)
  host.tick(110)
  assert(host.modal() and host.diagnostic() ~= "" and host.exists(close))
  assert(host.record() == saved and host.connected())
  host.activate(node .. 0)
  assert(host.sounds(sound, -1) == 0)
end

local function check_launcher_observation(runs_first)
  local category = "hud_swmenu 1"
  host.activate("hud_software")
  host.key("Left Shift", false)
  assert(host.exists(category))

  host.show_input_modal()
  host.release_at(-8, -8)
  assert(host.modal() and host.exists(category))
  host.dismiss()

  host.release_at(-8, -8)
  assert(host.exists(category) ~= runs_first)
  if not runs_first then
    host.activate("hud_software")
    host.key("Left Shift", false)
    assert(not host.exists(category))
  end
  assert(host.exists(close) and host.diagnostic() == "")
end

local function check_secondary_release(retained)
  host.select_input_probe()
  assert(host.input_probe_selected())
  host.secondary_release()
  assert(host.input_probe_selected() == retained)
  host.retire_input_probe()
end

local function exercise(name)
  local saved = host.record()
  local completed = name == "reopen"
  local flags = completed and 0x820 or 0x20
  assert(host.objective_mask() == flags and host.news_count() == (completed and 2 or 1))
  local first = host.article(1)
  local previous = host.article(host.news_count())
  practice(name, saved)
  if name == "failed" then
    failed_close(saved)
    return nil
  end

  local declined = name == "declined"
  if completed or name == "save" then
    check_launcher_observation(completed)
  end
  check_secondary_release(not declined and not completed)
  assert(host.exists(close) and host.record() == saved)
  host.click(close)
  assert(not host.connected() and host.route() == "127.0.0.1" and not host.authorized())
  assert(not host.exists(close))
  check_secondary_release(false)
  assert(host.objective_mask() == (declined and flags or 0x820))
  assert(host.news_count() == (declined and 1 or 2) and host.article(host.news_count()) == previous)
  if completed or declined then
    assert(host.article(1) == first)
  else
    assert(host.article_today(1) and host.article_type(1) == 0)
    assert(host.article_text(1, "data1") == " " and host.article_text(1, "data2") == " ")
    assert(host.article_text(1, "headline") == "hacker-elite:news.protovision.headline")
    assert(host.article_text(1, "details") == "hacker-elite:news.protovision.details")
  end
  return nil
end

return { exercise = exercise }
