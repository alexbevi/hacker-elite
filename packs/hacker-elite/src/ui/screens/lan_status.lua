-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message
local format_frequency = (...).lan_frequency.format

local pages = {
  router = {prefix = ""},
  ["modem-welcome"] = {body = "modem.guarded", subtitle = "main-server.subtitle", immediate = true},
  modem = {prefix = "modem.", subtitle = "main-server.subtitle", dial = true},
  hub = {prefix = "hub."},
  lock = {prefix = "lock.", subtitle = "main-server.subtitle"},
  bridge = {prefix = "bridge.", immediate = true},
  authentication = {prefix = "authentication.", subtitle = "main-server.subtitle", tall = true},
  ["lock-dialog"] = {prefix = "authentication.accepted.", tall = true, immediate = true},
  ["terminal-welcome"] = {prefix = "terminal.", subtitle = "main-server.subtitle", tall = true},
  terminal = {prefix = "terminal.accepted.", terminal = true, tall = true},
  transmitter = {prefix = "radio.transmitter.", immediate = true},
  receiver = {prefix = "radio.receiver."},
  ["main-server"] = {prefix = "main-server."},
  ["log-server"] = {prefix = "log-server."},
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
  return "form"
end

return {open = function() return "status" end, handle = function() return "" end, compose = compose}
