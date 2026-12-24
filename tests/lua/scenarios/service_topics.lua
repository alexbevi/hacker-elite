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
  local previous, saved = host.control(button), host.record()
  host.reserve(conflict)
  local foreign = host.control(conflict)
  host.click(button)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.control(conflict) == foreign and host.control(button) == previous)
  assert(not host.authorized() and host.record() == saved)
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

local function topics(address, site, heading, rows, restricted)
  local authorized = host.authorized()
  host.snapshot()
  for i, row in ipairs(rows) do
    host.frames(12)
    assert(host.caption(menu) == heading)
    local previous = 0
    for _, item in ipairs(rows) do
      local id = site .. "_topic " .. item[1]
      local y = host.bounds(id, "y")
      assert(host.caption(id) == item[2] and y > previous)
      previous = y
    end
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
      if i == 2 then host.key("Return", false) else host.click(advance(address)) end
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
  }, false)
  host.connect(address, false)
  assert(host.caption(subtitle) == "Public bulletin")
  host.key("Keypad Enter", false)
  assert(host.caption(menu) == "Bulletin index" and not host.authorized())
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
  host.click(password)
  host.text_input("wrong")
  host.frames(2)
  assert(not host.authorized() and host.log_count(address) == logs)
  host.key("Escape", false)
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
  assert(host.level() == 1 and host.caption(menu) == "Sequel notebook")
  assert(host.log_count(address) == logs + 1 and host.last_log(address) == "Password authentication accepted")
  assert(host.permits("project.read") == (not restricted))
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
  }, restricted)
  return nil
end

return {andromeda = andromeda, introversion = introversion}
