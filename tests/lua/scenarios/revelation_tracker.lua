-- SPDX-License-Identifier: GPL-3.0-or-later

local expected = {
  listening = "Listening...",
  populated = "Infected systems\n10.20.30.41 (time unavailable)\n10.20.30.40 at 16:4",
  ["after-cleanup"] = "Infected systems\n10.20.30.40 at 16:4",
  ["retained-clean"] = "Infected systems",
  empty = "No infected systems",
  unknown = "Infection history unavailable",
  long = "Infected systems" .. ("\n10.20.30.40 (time unavailable)"):rep(128),
}

local function verify(instance, phase, custom)
  local prefix = "revelation_tracker_"
  local suffix = " " .. instance
  local title = prefix .. "title" .. suffix
  local body = prefix .. "list" .. suffix .. " box"
  if phase == "closed" then
    assert(not host.exists(title) and not host.exists(body))
    assert(not host.exists("scrollbar " .. prefix .. "list" .. suffix))
  else
    local text = phase == "empty" and custom and "Network clear" or expected[phase]
    assert(host.caption(body) == text, phase .. ": " .. host.caption(body))
    local x = custom and 76 or 64
    assert(host.bounds(title, "x") == x and host.bounds(body, "x") == x)
  end
  return nil
end

local function reload_view(instance, phase)
  local prefix = "revelation_tracker_"
  local suffix = " " .. instance
  local title, close = prefix .. "title" .. suffix, prefix .. "close" .. suffix
  local body = prefix .. "list" .. suffix .. " box"
  local old_close = host.control(close)
  local old_body = host.control(body)
  local caption = host.caption(body)
  if phase == "listening" then host.mouse(close, true) end
  host.select_manifest("software-tracker-reload", phase)
  host.key("F5", false)
  if phase == "rejected" then
    assert(host.modal() and host.contains(host.diagnostic(), "fixture Tracker report reload"))
    assert(host.control(body) == old_body and host.control(close) == old_close)
    host.dismiss()
  else
    assert(host.diagnostic() == "" and host.control(body) ~= old_body)
    assert(host.bounds(title, "x") == (phase == "listening" and 76 or 84))
    if phase == "listening" then host.mouse(close, false) end
    host.activate_retired(old_close)
  end
  assert(host.caption(body) == caption and host.exists(title))
  return nil
end

return {verify = verify, reload_view = reload_view}
