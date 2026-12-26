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

return {verify = verify}
