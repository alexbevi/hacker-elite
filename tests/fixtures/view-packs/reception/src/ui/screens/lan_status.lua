-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router."

local function handle(state, action)
  if action ~= "arrive" then return "" end
  host.command("status", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, company, kind, note)
  assert((kind == "router" or kind == "hub") and company == "Fixture Company")
  host.string_arg("company", company)
  host.text("messagescreen_maintitle", host.format(prefix .. "title"), "title", 72, 82, 410, 30, "", "")
  host.text("messagescreen_subtitle", prefix .. "hub.subtitle", "subtitle", 72, 120, 410, 25, "", "")
  local body = prefix .. (kind == "hub" and "hub.body" or "body")
  if note ~= "" then
    host.text_arg("status", body)
    host.string_arg("note", note)
    body = host.format(prefix .. "with-note")
  end
  host.text("messagescreen_message", body, "clipped-body", 72, 163, 395, 200, "", "")
  host.reveal(kind == "hub" and 1000 or 2000)
  return "form"
end

return {open = function() return "preview" end, handle = handle, compose = compose}
