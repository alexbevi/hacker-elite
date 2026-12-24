-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message

local pages = {
  router = {prefix = ""},
  modem = {prefix = "modem.", subtitle = "main-server.subtitle", dial = true},
  hub = {prefix = "hub."},
  lock = {prefix = "lock.", subtitle = "main-server.subtitle"},
  transmitter = {prefix = "radio.transmitter.", immediate = true},
  receiver = {prefix = "radio.receiver."},
  ["main-server"] = {prefix = "main-server."},
  ["log-server"] = {prefix = "log-server."},
  ["fax-printer"] = {prefix = "fax-printer.", tall = true},
  ["session-key-server"] = {prefix = "session-key-server.", tall = true},
}

local function with_note(prefix, body, bind, note)
  host.text_arg("status", body)
  bind("note", note)
  return host.format(prefix .. "with-note")
end

local function message(prefix, page, address, note)
  local body = prefix .. page.prefix .. "body"
  if page.dial then
    host.string_arg("number", address)
    body = host.format(body)
  end
  local clue = host.cell(0, "note")
  if clue ~= "" then
    host.localize_ref(clue)
    body = with_note(prefix, body, host.text_arg, clue)
  end
  if note ~= "" then body = with_note(prefix, body, host.string_arg, note) end
  return body
end

local function compose(state, address, initial, count, selected, changed, company, kind, note)
  local page = assert(pages[kind], "Unknown LAN status")
  local title, prefix = service.title("lan-router", company)
  local subtitle = prefix .. (page.subtitle or page.prefix .. "subtitle")
  local height = (page.tall or note ~= "") and 200 or 100
  host.text("messagescreen_maintitle", title, "title", 54, 82, 410, 30, "", "")
  host.text("messagescreen_subtitle", subtitle, "subtitle", 54, 120, 410, 25, "", "")
  local body = message(prefix, page, address, note)
  host.text("messagescreen_message", body, note ~= "" and "clipped-body" or "body",
            54, 163, 395, height, "", "")
  if not page.immediate then host.reveal(2000) end
  return "form"
end

return {open = function() return "status" end, handle = function() return "" end, compose = compose}
