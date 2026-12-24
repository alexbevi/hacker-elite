-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message

local function status(prefix, address, modem)
  if not modem then return prefix .. "subtitle", prefix .. "body" end
  host.string_arg("number", address)
  return prefix .. "main-server.subtitle", host.format(prefix .. "modem.body")
end

local function compose(state, address, initial, count, selected, changed, company, modem, note)
  local title, prefix = service.title("lan-router", company)
  local subtitle, body = status(prefix, address, modem)
  local annotated = note ~= ""
  if annotated then
    host.text_arg("status", body)
    host.string_arg("note", note)
    body = host.format(prefix .. "with-note")
  end
  host.text("messagescreen_maintitle", title, "title", 54, 82, 410, 30, "", "")
  host.text("messagescreen_subtitle", subtitle, "subtitle", 54, 120, 410, 25, "", "")
  host.text("messagescreen_message", body, annotated and "clipped-body" or "body",
            54, 163, 395, annotated and 200 or 100, "", "")
  host.reveal(2000)
  return "form"
end

return {open = function() return "status" end, handle = function() return "" end, compose = compose}
