-- SPDX-License-Identifier: GPL-3.0-or-later
local title, subtitle = "messagescreen_maintitle", "messagescreen_subtitle"
local body, menu = "messagescreen_message", "menuscreen_subtitle"
local password = "passwordscreen_password"
local studio_code = "studio-fixture-key"

local function advance(address)
  return "messagescreen_click 1 " .. address
end

local function reload(manifest)
  host.manifest(manifest)
  host.key("F5", false)
end

local function continued(id, previous)
  local current = host.caption(id)
  assert(string.sub(current, 1, #previous) == previous and #current <= #previous + 1)
  return current
end

local function preview(button)
  local partial, original, saved = host.caption(body), host.control(button), host.record()
  reload("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  assert(not host.exists("partial") and host.control(button) == original and host.caption(body) == partial)
  host.dismiss()

  reload("replacement")
  assert(not host.exists(button), host.diagnostic())
  partial = continued("intro", partial)
  host.click("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid public welcome destination"))
  assert(host.exists("visit") and not host.exists(menu) and not host.exists(password))
  assert(not host.authorized() and host.record() == saved)
  host.dismiss()

  reload("original")
  assert(host.control(button) ~= original and not host.exists("visit"))
  continued(body, partial)
  assert(host.record() == saved)
end

local function failed_destination(button, conflict)
  local previous, saved, level = host.control(button), host.record(), host.level()
  host.reserve(conflict)
  local foreign = host.control(conflict)
  host.click(button)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.control(conflict) == foreign and host.control(button) == previous)
  assert(host.level() == level and host.record() == saved)
  host.dismiss()
  host.release(conflict)
end

local function welcome(address, name, heading, subheading, start, action)
  local logs = host.log_count(address)
  host.connect(address, false)
  local button = advance(address)
  assert(host.log_count(address) > logs and not host.authorized())
  assert(host.caption(title) == heading and host.caption(subtitle) == subheading)
  assert(host.caption(body) == "" and host.caption(button) == action and host.tooltip(button) == action)
  assert(host.bounds(button, "x") == 288 and host.bounds(button, "y") == 365)
  assert(host.bounds(button, "w") == 134 and host.bounds(button, "h") == 27)

  host.pause(true)
  host.key("Return", false)
  host.key("Keypad Enter", false)
  host.advance(998)
  local partial = host.caption(body)
  assert(host.exists(button) and string.sub(partial, 1, #start) == start)
  if name == "preview" then preview(button) end
  host.advance(1000)
  local full = host.caption(body)
  assert(#full > #partial and string.sub(full, 1, #partial) == partial)
  assert(host.diagnostic() == "" and not host.modal())
end

local function preview_reader(address, saved)
  local button = advance(address)
  assert(host.bounds(button, "x") == 288 and host.bounds(button, "y") == 365)
  assert(host.bounds(button, "w") == 134 and host.bounds(button, "h") == 27)
  assert(host.caption(button) == host.tooltip(button) and host.caption(body) == "")
  host.key("Keypad Enter", false)
  host.key("Return", false)
  host.advance(750)
  local partial, original = host.caption(body), host.control(button)
  assert(#partial > 0)
  reload("bad-reader")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  assert(host.control(button) == original and not host.exists("partial"))
  host.dismiss()

  reload("reader")
  assert(not host.exists(button) and host.exists("preview"), host.diagnostic())
  continued("preview", partial)
  local custom = host.control("preview")
  host.advance(250)
  assert(#host.caption("preview") > #partial)
  for _, action in ipairs({"invalid", "return"}) do
    if action == "invalid" then host.click(action) else host.key("Return", false) end
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid service topic return"))
    assert(host.control("preview") == custom and host.record() == saved)
    host.dismiss()
  end

  partial = host.caption("preview")
  reload("original")
  assert(host.control(button) ~= original and not host.exists("preview"))
  continued(body, partial)
  host.click(button)
end

local function add_note(address, saved)
  local row = "introversion_topic draft"
  assert(not host.exists(row))
  host.select_manifest("studio", "extended")
  host.key("F5", false)
  assert(host.exists(row), host.diagnostic())
  host.advance(1000)
  assert(host.caption(row) == "Working draft")
  host.click(row)
  assert(host.caption(subtitle) == "Working draft")
  host.advance(2000)
  assert(host.caption(body) == "This note was added while the notebook was open.")
  host.click(advance(address))
  assert(host.exists(row) and host.level() == 1)
  host.select_manifest("studio", "original")
  host.key("F5", false)
  assert(not host.exists(row) and host.exists("introversion_topic overview"))
  assert(host.level() == 1 and host.record() == saved)
end

local function preview_index(address, site, rows, restricted)
  local first = site .. "_topic " .. rows[1][1]
  local last = site .. "_topic " .. rows[#rows][1]
  local level = host.level()
  host.pause(true)
  host.advance(375)
  local x = host.bounds(last, "x")
  assert(host.bounds(first, "x") == 70 and x > -310 and x < 0)
  local original, saved = host.control(first), host.record()
  reload("bad-index")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  assert(host.control(first) == original and not host.exists("partial"))
  host.dismiss()

  reload("index")
  assert(not host.exists(first) and host.exists("first"), host.diagnostic())
  local moved = host.bounds("first", "x")
  assert(moved >= x - 2 and moved <= x + 2)
  host.advance(1000)
  local custom = host.control("first")
  local function rejected(action)
    host.click(action)
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid service topic"))
    assert(host.control("first") == custom and not host.exists(body))
    assert(host.level() == level and host.record() == saved)
    host.dismiss()
  end
  rejected("foreign")
  if restricted then
    rejected("first")
  else
    failed_destination("first", subtitle)
    host.click("first")
    assert(host.caption(subtitle) == rows[1][2] and host.level() == level)
    preview_reader(address, saved)
    assert(host.control("first") ~= custom and not host.exists(first))
  end
  reload("original")
  assert(host.control(first) ~= original and not host.exists("first"))
  if site == "introversion" and not restricted then add_note(address, saved) end
  assert(host.level() == level and host.record() == saved)
  host.pause(false)
end

local function check_index(site, heading, rows)
  assert(host.caption(menu) == heading)
  for i, row in ipairs(rows) do
    local id = site .. "_topic " .. row[1]
    assert(host.caption(id) == row[2])
    assert(host.bounds(id, "x") == 70 and host.bounds(id, "y") == 121 + (i - 1) * 36)
    assert(host.bounds(id, "w") == 345 and host.bounds(id, "h") == 27)
  end
end

local function replacement_navigation(address, site, rows)
  host.pause(true)
  reload("topic-navigation")
  host.advance(1000)
  local saved, level = host.record(), host.level()
  host.click(site .. "_topic " .. rows[1][1])
  assert(host.caption(subtitle) == rows[2][2], host.diagnostic())
  assert(host.destination() == address and host.level() == level and host.record() == saved)
  local back = advance(address)
  local reader = host.control(back)
  host.click(back)
  local error = host.diagnostic()
  assert(host.contains(error, "Invalid service topic return"), error)
  assert(host.modal() and host.control(back) == reader and not host.exists(menu))
  assert(host.destination() == address and host.level() == level and host.record() == saved)
  host.dismiss()

  reload("original")
  host.click(back)
  assert(host.exists(menu) and host.record() == saved and host.level() == level)
  reload("original")
  host.pause(false)
end

local function topics(address, site, heading, rows, name)
  local restricted = name == "restricted"
  if name ~= "restored" then preview_index(address, site, rows, restricted) end
  if name == "preview" then replacement_navigation(address, site, rows) end
  local authorized = host.authorized()
  host.snapshot()
  for i, row in ipairs(rows) do
    host.frames(12)
    check_index(site, heading, rows)
    local id = site .. "_topic " .. row[1]
    local control = host.control(id)
    host.click(id)
    if restricted then
      assert(host.control(id) == control and not host.exists(body))
    else
      host.frames(20)
      assert(host.caption(subtitle) == row[2] and host.caption(body) ~= "")
      if row[3] then assert(host.contains(host.caption(body), row[3])) end
      assert(host.authorized() == authorized and host.destination() == address)
      assert(host.same_world_except_date())
      if i == 2 then
        host.key("Return", false)
      elseif i == 3 then
        host.key("Keypad Enter", false)
      else
        host.click(advance(address))
      end
    end
    assert(host.caption(menu) == heading and host.same_world_except_date())
  end
  host.home()
  assert(not host.authorized() and not host.exists(site .. "_topic " .. rows[1][1]))
end

local function andromeda(name, address)
  host.pause(false)
  welcome(address, name, "Andromeda", "Public bulletin", "This relay is open", "Open bulletin")
  if name == "preview" then failed_destination(advance(address), menu) end
  host.snapshot()
  host.click(advance(address))
  assert(host.same_world_except_date())
  assert(host.exists(menu) and not host.exists(password) and not host.authorized())
  host.pause(false)
  topics(address, "andromeda", "Bulletin index", {
    {"charter", "Charter", "privacy and access"},
    {"directory", "Directory", "12 February 2010"},
    {"support", "Support network", "Their names remain private"},
  }, name)
  host.connect(address, false)
  assert(host.caption(subtitle) == "Public bulletin")
  host.key("Keypad Enter", false)
  assert(host.caption(menu) == "Bulletin index" and not host.authorized())
  host.home()
  return nil
end

local function action_failure(name, address)
  host.pause(false)
  welcome(address, name, "Andromeda", "Public bulletin", "This relay is open", "Open bulletin")

  local button = advance(address)
  local previous, saved = host.control(button), host.record()
  host.reserve(menu)
  host.click(button)
  assert(host.modal() and host.control(button) == previous)
  assert(host.record() == saved and not host.authorized())
  local diagnostic = host.diagnostic()
  if name == "action-failure-desktop" then
    assert(host.caption("msgbox_title") == "Pack action notice")
    assert(diagnostic ~= "" and not host.contains(diagnostic, "Action failure notice could not be shown"))
  else
    assert(host.caption("msgbox_title") == "Action failed")
    assert(host.contains(diagnostic, "desktop-action-failure: Action failure notice could not be shown"))
  end
  host.dismiss()
  host.release(menu)
  host.click(button)
  assert(host.exists(menu) and not host.modal() and host.diagnostic() == "")
  host.home()
  return nil
end

local function andromeda_alias(name, address)
  host.pause(false)
  welcome(address, name, "Andromeda", "Public bulletin", "This relay is open", "Open bulletin")
  host.pause(false)
  host.click(advance(address))
  host.advance(1000)
  assert(host.caption(menu) == "Bulletin index")
  host.snapshot()
  host.click("andromeda_topic charter")
  host.advance(2000)
  assert(host.caption(subtitle) == "Directory")
  assert(host.contains(host.caption(body), "privacy and access"))
  assert(host.same_world_except_date() and not host.authorized())
  host.key("Return", false)
  assert(host.caption(menu) == "Bulletin index")
  assert(host.same_world_except_date() and host.destination() == address)
  host.home()
  host.connect(address, false)
  assert(host.caption(subtitle) == "Public bulletin" and not host.authorized())
  host.home()
  return nil
end

local function discover(address)
  assert(host.role(address) == "introversion" and not host.listed(address) and host.link(address) == -1)
  local id = host.launch("IP_Lookup", 10)
  host.click("iplookup_display " .. id)
  host.key("Escape", false)
  host.text_input(address)
  host.click("iplookup_go " .. id)
  for _ = 1, 30 do
    if host.lookup_ready() then break end
    host.frames(1)
  end
  assert(host.lookup_ready() and host.link(address) >= 0)
  host.click("iplookup_close " .. id)
end

local function reject_password(address, logs)
  host.click(password)
  host.key("Escape", false)
  host.text_input("wrong")
  host.frames(2)
  assert(not host.authorized() and host.log_count(address) == logs)
  host.key("Escape", false)
end

local function check_login(address, logs, operation, restricted)
  assert(host.level() == 1)
  assert(host.log_count(address) == logs + 1 and host.last_log(address) == "Password authentication accepted")
  assert(host.permits(operation) == (not restricted))
end

local function sign_in(address, restricted)
  local logs = host.log_count(address)
  if not restricted then failed_destination(advance(address), password) end
  assert(not host.can_submit(studio_code) and not host.authorized())
  if restricted then
    host.click(advance(address))
    host.pause(false)
  else
    host.pause(false)
    host.key("Return", false)
  end
  host.frames(2)
  assert(host.caption("passwordscreen_maintitle") == "Introversion Software" and not host.exists("useridscreen_name"))
  reject_password(address, logs)
  if restricted then
    host.text_input(studio_code)
    host.frames(2)
  else
    local task = host.launch("Password_Breaker", 4)
    host.click("passwordbreaker " .. task)
    host.click(password)
    assert(host.breaker() == "targeted")
    for _ = 1, 250 do
      if host.authorized() then break end
      host.frames(1)
    end
    assert(host.breaker() == "")
  end
  assert(host.caption(menu) == "Sequel notebook")
  check_login(address, logs, "project.read", restricted)
end

local function introversion(name, address)
  host.pause(false)
  discover(address)
  welcome(address, name, "Introversion Software", "Staff archive", "This archive holds", "Sign in")
  local restricted = name == "restricted"
  sign_in(address, restricted)
  topics(address, "introversion", "Sequel notebook", {
    {"overview", "Project overview"}, {"review", "Review of Uplink"},
    {"field-teams", "Field teams"}, {"network", "A visual network"},
    {"multiplayer", "A shared world"}, {"other", "Other proposals"},
  }, name)
  return nil
end

local function personal(name, address)
  host.connect(address, false)
  assert(host.caption("passwordscreen_maintitle") == "Fixture Company's personal computer")
  assert(not host.exists("plot-personal_topic files"))
  assert(not host.can_submit("personal-fixture-code") and not host.prepare_cancel(20))
  reject_password(address, host.log_count(address))
  host.click("passwordscreen_codes")
  host.frames(20)
  assert(host.authorized() and host.permits("personal.browse"))
  assert(host.caption("menuscreen_maintitle") == "Fixture Company's personal computer")
  check_index("plot-personal", "Personal workspace", {{"files", "Files"}, {"mail", "Mail settings"}})
  host.click("plot-personal_topic files")
  assert(host.caption("fileserverscreen_subtitle") == "Files" and host.permits("files.list"))
  assert(string.sub(host.caption("fileserverscreen_file 0"), 1, 13) == "Personal note")
  assert(string.sub(host.caption("fileserverscreen_file 1"), 1, 12) == "Wind archive")
  host.click("fileserverscreen_click 2 " .. address)
  host.frames(12)
  host.click("plot-personal_topic mail")
  assert(host.caption(subtitle) == "Mail settings")
  return nil
end

local launcher = "protovision_simulation_open"
local briefing = "protovision_topic briefing"
local close_exercise = "protovision_simulation_close"

local function rejected_launch(control, saved)
  local previous = host.control(control)
  host.click(control)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid service topic return"))
  assert(not host.exists(close_exercise) and host.control(control) == previous)
  assert(host.level() == 1 and host.record() == saved)
  host.dismiss()
end

local function preview_briefing()
  host.pause(true)
  local saved = host.record()
  host.advance(2450)
  local partial = host.caption(body)
  assert(#partial > 0 and host.bounds(launcher, "x") < 0)
  host.release_at(90, 375)
  host.key("Return", false)
  assert(not host.modal() and not host.exists(close_exercise) and host.caption(body) == partial)
  reload("reader")
  continued("preview", partial)
  assert(host.bounds("custom-launcher", "x") < 0)
  rejected_launch("invalid", saved)

  host.advance(3000)
  local revealed = host.caption("custom-launcher")
  assert(host.bounds("custom-launcher", "x") == 310 and revealed == "Open ")
  reload("bad-reader")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  assert(host.caption("custom-launcher") == revealed)
  host.dismiss()
  reload("original")
  assert(host.caption(launcher) == revealed and host.bounds(launcher, "x") == 56)
  host.advance(1000)
  assert(host.caption(launcher) == "Open exercise" and host.record() == saved)
  host.pause(false)
  host.key("Keypad Enter", false)
  assert(host.exists(briefing) and not host.exists(launcher))
  host.frames(12)
  host.click(briefing)
end

local function enter_exercise(name)
  host.click(briefing)
  if name == "preview" then preview_briefing() end
  assert(host.caption(subtitle) == "Simulation briefing" and host.caption(body) == "")
  host.advance(4999)
  local partial = host.caption(body)
  host.advance(1)
  assert(#host.caption(body) > #partial and host.caption(launcher) == "")
  host.advance(76)
  assert(host.caption(launcher) == "" and host.bounds(launcher, "x") < 0)
  host.advance(1)
  assert(host.caption(launcher) == "O" and host.bounds(launcher, "x") == 56)
  assert(host.bounds(launcher, "y") == 365 and host.bounds(launcher, "w") == 180 and host.bounds(launcher, "h") == 27)
  local target = launcher
  if name == "preview" then
    reload("reader")
    target = "custom-launcher"
    assert(host.caption(target) == "O" and host.bounds(target, "x") == 310)
  end
  if name == "reopen" then
    local title = host.start_tutorial()
    local x, y = host.bounds(title, "x"), host.bounds(title, "y")
    host.mouse(title, true)
    host.drag_to(x + 31, y + 21)
    assert(host.bounds(title, "x") == x + 30)
    local saved = host.record()

    host.activate(target)
    host.key("Left Shift", false)
    assert(host.exists(close_exercise) and not host.exists(target) and host.record() == saved)
    local node = "protovision_simulation_node 0"
    host.sounds("sounds/zap.wav", -1)
    host.mouse(node, false)
    assert(host.bounds(title, "x") == host.bounds(node, "x"))
    assert(host.sounds("sounds/zap.wav", -1) == 0, "Simulation received the captured release")
    host.retire_tutorial()
  else
    local saved = host.record()
    host.click(target)
    assert(host.exists(close_exercise) and not host.exists(target) and host.record() == saved)
  end
  if name == "preview" then host.manifest("original") end
end

local function game_server(address, restricted)
  local code = restricted and "game-fixture-key" or "joshua"
  assert(host.role(address) == "protovision" and host.challenge(address, code, -1))
  host.connect(address, false)
  assert(host.caption("passwordscreen_maintitle") == "Protovision")
  assert(not host.exists(body) and not host.exists("useridscreen_name"))
  if not restricted then
    local task = host.launch("Password_Breaker", 4)
    host.click("passwordbreaker " .. task)
    host.click(password)
    host.frames(12)
    assert(host.breaker() == "targeted" and host.breaker_progress("threshold") == -1)
    assert(host.breaker_progress("locked") == 0 and not host.authorized())
    host.click("passwordbreaker_close " .. task)
  end
  return code
end

local function protovision(name, address)
  local restricted = name == "restricted"
  local code = game_server(address, restricted)
  local logs = host.log_count(address)
  reject_password(address, logs)
  host.text_input(code)
  host.frames(12)
  check_login(address, logs, "games.browse", restricted)
  assert(host.caption("menuscreen_maintitle") == "Protovision")
  check_index("protovision", "Game server", {{"briefing", "Simulation briefing"}, {"hints", "Hints"}})
  local hints = host.control("protovision_topic hints")
  host.click("protovision_topic hints")
  if restricted then
    assert(host.control("protovision_topic hints") == hints and not host.exists(body))
    host.click(briefing)
    assert(host.exists(briefing) and not host.exists(launcher) and not host.exists(body))
    host.home()
    assert(not host.authorized())
    return nil
  end
  host.frames(20)
  local clue = host.caption(body)
  assert(host.contains(clue, "Introversion Software") and not host.contains(clue, "128.128.128.128"))
  if name == "preview" then
    reload("reader")
    assert(host.caption("custom-launcher") == "Open exercise")
    rejected_launch("custom-launcher", host.record())
    reload("original")
  end
  host.key("Return", false)
  host.frames(12)
  enter_exercise(name)
  assert(host.log_count(address) == logs + 1)
  return nil
end

return {action_failure = action_failure, andromeda = andromeda, andromeda_alias = andromeda_alias, introversion = introversion, personal = personal, protovision = protovision}
