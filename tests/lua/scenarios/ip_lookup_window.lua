-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function play()
  local suffix = " " .. host.instance()
  local go = "iplookup_go" .. suffix
  local field = "iplookup_display" .. suffix
  local close = "iplookup_close" .. suffix

  assert(host.bounds(field, "x") == 351 and host.bounds(close, "x") == 540)
  assert(host.caption(field) == "Game address")
  assert(host.rgb(306, 445) == 0x50a01e)
  local previous = host.control(field)

  click(field)
  host.key("Escape", false)
  host.text_input("absent in fixture")
  host.key("Return", false)
  assert(host.caption(field) == "absent in fixture\n")
  host.advance(600)

  click("svb_priority 0")
  assert(host.same_task() and host.control(field) == previous)
  assert(host.caption(field) == "absent in fixture\n")

  click(go)
  for _ = 1, 30 do
    host.advance(100)
    if host.caption(field) == "Not in this game" then break end
  end
  assert(host.caption(field) == "Not in this game" and host.diagnostic() == "")
  click(close)
  assert(not host.same_task() and not host.exists(field))
  return nil
end

return {play = play}
