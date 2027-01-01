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

local function reload()
  local suffix = " " .. host.instance()
  local probe = host.probe()
  local prefix = probe and "ipprobe_" or "iplookup_"
  local display = prefix .. "display" .. suffix
  local address = prefix .. "address" .. suffix
  local go = prefix .. "find" .. suffix
  local close = prefix .. "close" .. suffix
  local result = probe and "Probe found no computer" or "Lookup found no address"
  local cpu = host.control("svb_priority 0")
  local retired = host.control(close)
  click(display)
  host.key("Escape", false)
  host.text_input("unlisted")
  assert(host.caption(display) == "unlisted")

  host.point_at(display)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.same_task() and host.control("svb_priority 0") == cpu)
  assert(not host.exists(display) and host.bounds(address, "x") == (probe and 336 or 335))
  assert(host.caption(address) == "unlisted")
  host.activate_retired(retired)
  host.tick(1)
  assert(host.same_task(), "Retired IP window close reached the running task")
  host.text_input(" fixture")
  assert(host.caption(address) == "unlisted fixture", "Input focus did not follow the field")

  click(go)
  for _ = 1, 90 do
    local visible = host.caption(address)
    if #visible > 0 and result:sub(1, #visible) == visible then break end
    host.tick(100)
  end
  local partial = host.caption(address)
  assert(#partial > 0 and #partial < #result and result:sub(1, #partial) == partial,
         "New query action did not start the result reveal")
  host.point_at(address)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  local carried = host.caption(address)
  assert(host.same_task(), "Reload changed the running task or its selection")
  assert(carried:sub(1, #partial) == partial and result:sub(1, #carried) == carried,
         ("Reload changed result prefix from %q to %q"):format(partial, carried))
  host.tick(2000)
  assert(host.caption(address) == result, "Reloaded result reveal stalled")

  local accepted = host.control(address)
  host.select_manifest("software-lookup-reload", "bad-feedback")
  host.point_at(address)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Lookup feedback cannot use an unavailable host name"))
  assert(host.control(address) == accepted and host.caption(address) == result and host.same_task())
  host.dismiss()

  host.select_manifest("software-lookup-reload", "bad")
  host.point_at(address)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Editor requires a stationary region on this view"))
  assert(host.control(address) == accepted and host.caption(address) == result and host.same_task())
  host.dismiss()
  click(close)
  host.tick(1)
  assert(not host.exists(address) and not host.exists("svb_priority 0"))
  return nil
end

return {play = play, reload = reload}
