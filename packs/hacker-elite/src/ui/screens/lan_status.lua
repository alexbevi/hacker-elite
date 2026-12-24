-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message
local format_frequency = (...).lan_frequency.format

local function ok(id, command)
  return {id = id, command = command, x = 300, width = 45, enter = true}
end

local pages = {
  router = {prefix = ""},
  ["modem-welcome"] = {
    body = "modem.guarded", subtitle = "main-server.subtitle", immediate = true,
    gate = {id = "lan_modem_password", label = "modem.open", command = "password", x = 296, width = 96},
  },
  modem = {prefix = "modem.", subtitle = "main-server.subtitle", dial = true},
  hub = {prefix = "hub."},
  lock = {prefix = "lock.", subtitle = "main-server.subtitle"},
  bridge = {prefix = "bridge.", immediate = true, locks = {prefix = "bridge.", suffix = "bridge", width = 188}},
  authentication = {
    prefix = "authentication.", subtitle = "main-server.subtitle", tall = true,
    gate = ok("lan_authentication_ok", "authenticate"),
  },
  ["lock-dialog"] = {
    prefix = "authentication.accepted.", tall = true, immediate = true,
    locks = {prefix = "authentication.", suffix = "locks", width = 160},
  },
  ["terminal-welcome"] = {
    prefix = "terminal.", subtitle = "main-server.subtitle", tall = true,
    gate = ok("lan_terminal_ok", "password"),
  },
  terminal = {prefix = "terminal.accepted.", terminal = true, tall = true},
  transmitter = {prefix = "radio.transmitter.", immediate = true},
  receiver = {prefix = "radio.receiver."},
  ["main-server"] = {prefix = "main-server.", gate = ok("lan_main_server_ok", "authenticate")},
  ["log-server"] = {prefix = "log-server.", gate = ok("lan_log_server_ok", "password")},
  ["fax-printer"] = {prefix = "fax-printer.", tall = true},
  ["session-key-server"] = {prefix = "session-key-server.", tall = true},
}

local function with_note(prefix, body, bind, note)
  host.localize_ref(body)
  host.text_arg("status", body)
  bind("note", note)
  return host.format(prefix .. "with-note")
end

local function terminal_notes(prefix, body, dial_up, count)
  if dial_up ~= "" then
    host.string_arg("number", dial_up)
    local number = host.format(prefix .. "terminal.dial-up")
    host.localize_ref(number)
    body = with_note(prefix, body, host.text_arg, number)
  end
  if count > 0 then
    local lines = {}
    for i = 1, count do
      local line = format_frequency(prefix .. "radio.note", host.number(i, "frequency"))
      host.localize_ref(line)
      lines[i] = host.message_text(line)
    end
    body = with_note(prefix, body, host.string_arg, table.concat(lines, "\n"))
  end
  return body
end

local function message(prefix, page, address, note, dial_up, count)
  local body = prefix .. (page.body or page.prefix .. "body")
  if page.dial then
    host.string_arg("number", address)
    body = host.format(body)
  end
  if page.terminal then body = terminal_notes(prefix, body, dial_up, count) end
  local clue = host.cell(0, "note")
  if clue ~= "" then
    host.localize_ref(clue)
    body = with_note(prefix, body, host.text_arg, clue)
  end
  if note ~= "" then body = with_note(prefix, body, host.string_arg, note) end
  return body
end

local lock_actions = {"enable", "disable"}

local function buttons(page, prefix, kind)
  local gate = page.gate
  if gate then
    local label = prefix .. (gate.label or page.prefix .. "ok")
    host.text(gate.id, label, "center", gate.x, 370, gate.width, 24, kind, "")
  end
  local locks = page.locks
  if locks then
    for row, action in ipairs(lock_actions) do
      local id = "lan_" .. action .. "_" .. locks.suffix
      local label = prefix .. locks.prefix .. action
      host.text(id, label, "center", 65, 265 + (row - 1) * 35, locks.width, 25, action, "")
    end
  end
end

local function compose(state, address, initial, count, selected, changed, company, kind, note, dial_up)
  local page = assert(pages[kind], "Unknown LAN status")
  local title, prefix = service.title("lan-router", company)
  local subtitle = prefix .. (page.subtitle or page.prefix .. "subtitle")
  local height = (page.tall or note ~= "") and 200 or 100
  host.text("messagescreen_maintitle", title, "title", 54, 82, 410, 30, "", "")
  host.text("messagescreen_subtitle", subtitle, "subtitle", 54, 120, 410, 25, "", "")
  local body = message(prefix, page, address, note, dial_up, count)
  host.text("messagescreen_message", body, note ~= "" and "clipped-body" or "body",
            54, 163, 395, height, "", "")
  if not page.immediate then host.reveal(2000) end
  buttons(page, prefix, kind)
  return "form"
end

local function arrival(kind)
  if kind == "file-server" then return "retain" end
  if kind == "modem" then return "password" end
  return "status"
end

local pending = {modem = "modem-welcome", terminal = "terminal-welcome"}

local confirmation = {
  authentication = "hacker-elite:desktop.lan-locks.",
  bridge = "hacker-elite:desktop.lan-bridge.",
}

local function handle(state, action, flag, kind)
  if action == "lock-confirmation" then
    local prefix = assert(confirmation[kind])
    host.command("confirm", prefix .. (flag and "enabled" or "disabled"))
    return state
  end
  if action == "admission" then
    if flag == "pending" then
      host.command("shared", assert(pending[kind]))
    elseif flag == "granted" then
      host.command("shared", "lock-dialog")
    else
      host.command("node", "")
    end
    return state
  end
  if action == "arrive" then
    host.command(arrival(kind), "")
    return state
  end
  if kind == "" then
    if action ~= "enable" and action ~= "disable" then return "" end
    host.command(action .. "-locks", "")
    return state
  end
  local gate = pages[kind].gate
  if not gate or (action ~= kind and not (action == "return" and gate.enter)) then return "" end
  host.command(gate.command, "")
  return state
end

return {open = function() return "status" end, handle = handle, compose = compose}
