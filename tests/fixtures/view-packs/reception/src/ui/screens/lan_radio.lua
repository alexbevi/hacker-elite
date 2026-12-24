-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router.radio."

local function compose(state, address, initial, count, selected, changed, frequency, status)
  if initial then
    host.field("dial", 86, 225, 300, 26, "clipped-body")
    host.field("signal", 86, 329, 300, 30, "clipped-body")
    host.text("half", prefix .. "up_fine", "button", 86, 257, 80, 25, "raise", "")
  end
  host.integer_arg("ghz", frequency // 10)
  host.integer_arg("tenth", frequency % 10)
  host.caption("dial", host.format(prefix .. "note"), "", 0)
  host.caption("signal", prefix .. (status == "testing" and "test" or status), "", 0)
  return "form"
end

local function handle(state, action, running, frequency, waits)
  if action == "timer" then
    if waits > 2 then
      host.command("after", "0")
    elseif waits == 1 then
      host.command("after", "12")
    else
      host.command("reply", "")
    end
  elseif action == "raise" then
    host.command("tune", tostring(frequency + 5))
  elseif action == "return" then
    host.command("tune", tostring(frequency - 5))
  else
    return ""
  end
  return state
end

return {open = function() return "replacement" end, compose = compose, handle = handle}
