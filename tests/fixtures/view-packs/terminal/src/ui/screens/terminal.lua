-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:remote.console."

local function open()
  return "/"
end

local function compose(directory, deleted)
  host.output_style(key .. "blank")
  for slot = 0, 20 do
    local id = slot == 0 and deleted and "deleted line 0" or "line " .. slot
    host.region(id, 25, 51 + slot * 15, 380, 15, "output", "")
  end
  host.region("draft", 25, 372, 345, 15, "edit", "")
  host.text("submit", key .. "post", "button", 370, 372, 50, 15, "submit", "")
  return directory .. ":>"
end

local function handle(directory, action, value)
  if action == "text" then host.reveal(value, 200) end
  if action == "execute" then
    assert(directory == "usr")
    local feedback = host.apply()
    if value == "calibration probe" then
      assert(feedback == "faith-succeeded")
      host.enqueue("text", "Replacement view received program feedback.", 0)
    else
      assert(feedback == "applied")
    end
  end
  if action == "erase" and value == "sys" then
    assert(host.apply() == "applied")
  end
  if action == "shutdown" then
    assert(directory == "sys" and host.command("console.shutdown", "") == "kernel-missing")
    error("rejected shutdown")
  end
  if action == "submit" then host.navigate("exit") end
  return directory
end

return { open = open, compose = compose, handle = handle }
