-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router."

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
  return "form"
end

return {open = function() return "terminal" end, handle = function() return "" end, compose = compose}
