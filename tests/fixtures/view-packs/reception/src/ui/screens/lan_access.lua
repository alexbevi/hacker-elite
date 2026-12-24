-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router."

local gates = {
  ["main-server"] = {"lan_main_server_ok", "main-server.ok", "authenticate"},
  ["log-server"] = {"lan_log_server_ok", "log-server.ok", "password"},
  authentication = {"lan_authentication_ok", "authentication.ok", "authenticate"},
  ["modem-welcome"] = {"lan_modem_password", "modem.open", "password"},
  ["terminal-welcome"] = {"fixture_terminal_continue", "terminal.ok", "password"},
}

local function handle(state, action, flag, button)
  if action == "arrive" then
    local destination = ({["file-server"] = "retain", modem = "password"})[button] or "status"
    host.command(destination, "")
    return state
  end
  if button == "" then
    if action ~= "close" and action ~= "open" then return "" end
    host.command(action == "close" and "enable-locks" or "disable-locks", "")
    return state
  end
  local gate = gates[button]
  if not gate or (action ~= button and (action ~= "return" or button == "modem-welcome")) then return "" end
  host.command(gate[3], "")
  return state
end

local function compose(state, address, initial, count, selected, changed, company, kind, note, dial_up)
  local body = prefix .. "hub.body"
  local duration = 2000
  if kind == "authentication" then
    body = prefix .. "authentication.body"
    duration = 1000
  elseif kind == "lock-dialog" then
    duration = 500
  elseif kind == "bridge" then
    body = prefix .. "lock.body"
    duration = 400
  elseif kind == "modem-welcome" then
    assert(address == "" and count == 0 and note == "" and dial_up == "" and host.cell(0, "note") == "")
    body = prefix .. "lock.body"
    duration = nil
  elseif kind == "terminal-welcome" then
    assert(count == 0 and note == "" and dial_up == "" and host.cell(0, "note") == "")
    body = prefix .. "terminal.body"
  elseif kind == "terminal" and count > 0 then
    assert(count == 3 and note == "Dispatch closes at midnight.")
    local last = host.number(count, "frequency")
    host.integer_arg("ghz", last // 10)
    host.integer_arg("tenth", last % 10)
    body = host.format(prefix .. "radio.frequency")
  end
  host.string_arg("company", company)
  host.text("messagescreen_maintitle", host.format(prefix .. "title"), "title", 72, 82, 410, 30, "", "")
  host.text("messagescreen_subtitle", prefix .. "hub.subtitle", "subtitle", 72, 120, 410, 25, "", "")
  host.text("messagescreen_message", body, "body", 72, 163, 395, 200, "", "")
  if duration then host.reveal(duration) end
  local gate = gates[kind]
  if gate then host.text(gate[1], prefix .. gate[2], "center", 310, 374, 90, 24, kind, "") end
  if kind == "lock-dialog" or kind == "bridge" then
    local labels = kind == "bridge" and "bridge." or "authentication."
    host.text("fixture_close_locks", prefix .. labels .. "enable", "center", 72, 265, 195, 25, "close", "")
    host.text("fixture_open_locks", prefix .. labels .. "disable", "center", 72, 300, 195, 25, "open", "")
  end
  return "form"
end

return {open = function() return "terminal" end, handle = handle, compose = compose}
