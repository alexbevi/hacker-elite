-- SPDX-License-Identifier: GPL-3.0-or-later
local function timing(id, ordinary)
  local button = id .. "_mainmenu"
  assert(host.animating() and host.caption(id) == " " and not host.exists(button))
  host.update(5999)
  assert(host.caption(id) == " ")
  host.update(6000)
  host.update(6500)
  local partial = host.caption(id)
  assert(partial ~= " " and #partial > 0 and not host.exists(button))
  host.update(10999)
  assert(not host.exists(button))
  host.update(11000)
  assert(host.at(button, 984, 728, 32, 32))
  local visible = host.caption(id)
  host.update(40000)
  assert(not host.animating())
  if ordinary then assert(#host.caption(id) > #visible) end
end

local function replacement()
  host.update(8200)
  host.update(8400)
  assert(host.caption("disavowed") ~= " " and not host.exists("disavowed_mainmenu"))
  host.reload(9000)
  assert(not host.exists("disavowed") and host.caption("notice") == " ")
  host.update(9074)
  assert(host.caption("notice") == " ")
  host.update(9075)
  host.update(9175)
  assert(host.caption("notice") == "Connection to the gateway lost.")
  host.update(9199)
  assert(not host.exists("leave"))
  host.update(9200)
  assert(host.at("leave", 892, 736, 16, 16) and not host.animating())
  host.update(30000)
  assert(not host.exists("disavowed_mainmenu"))
  host.reload(4294967280)
  host.update(58)
  assert(host.caption("notice") == " ")
  host.update(59)
  host.update(183)
  assert(not host.exists("leave"))
  host.update(184)
  assert(host.exists("leave") and not host.animating())
end

local function recovery()
  local prefix = "recovery_quicksave "
  host.slots(false)
  assert(not host.exists(prefix .. "0"))
  host.slots(true)
  for i = 0, 4 do
    assert(host.at(prefix .. i, 892 + i * 17, 736, 15, 15))
  end
  local tooltip = host.tooltip(prefix .. "0")
  assert(string.sub(tooltip, 1, 19) == "Load quicksave 1 - ")
  assert(string.sub(tooltip, -22) == "(saved 2000-01-01 UTC)")
  assert(host.tooltip(prefix .. "1") == "Quicksave slot 2 - unreadable")
  assert(host.tooltip(prefix .. "2") == "Quicksave slot 3")
  assert(host.select(prefix .. "1") == 0 and host.select(prefix .. "2") == 0)
  assert(host.select(prefix .. "0") == 1)
  host.slots(false)
  assert(not host.exists(prefix .. "0"))
end

local function run(variant)
  if variant == "slots" then
    recovery()
  elseif variant == "reload" then
    replacement()
  elseif variant == "late" then
    host.update(25678)
    host.update(29999)
    assert(not host.exists("disavowed_mainmenu"))
    host.update(30000)
    assert(host.exists("disavowed_mainmenu"))
  else
    timing(variant == "loss" and "connection_lost" or "disavowed", variant == "ordinary")
  end
  return nil
end

local function check_speed(scenario, speed, terminal)
  if scenario == "kernel-custom-clock" then
    assert(not terminal and speed == 2, "The dispatch flow did not use its chosen speed rule")
  elseif scenario == "kernel-custom" then
    assert(not terminal and speed == 1, "A nonterminal update changed the existing speed")
  else
    assert(terminal and speed == 0, "The terminal update did not stop the clock")
  end
  return nil
end

local function reject_speed(error_message)
  assert(error_message == "Invalid post-dispatch speed", "Invalid speed did not reach terminal candidate validation")
  return nil
end

local function reload_recovery()
  local slot, stale = "recovery_quicksave 0", "recovery_quicksave 4"
  local original, body = host.control(slot), host.control("disavowed")
  assert(original ~= 0 and body ~= 0)

  host.reload("hidden-ending-recovery", "broken-ending")
  assert(host.modal() and host.control(slot) == original and host.control("disavowed") == body)
  host.click("msgbox_close")

  host.reload("hidden-ending-recovery", "")
  assert(host.control(slot) == 0 and host.control("disavowed") ~= body and not host.modal())
  host.activate_retired(original)
  host.update(101)
  assert(host.ended() and not host.modal() and host.same_primary())
  host.delete_quicksave(4)

  local hidden = host.control("disavowed")
  host.reload("broken-slots", "")
  assert(host.modal() and host.control(slot) == 0 and host.control("disavowed") == hidden)
  host.click("msgbox_close")

  host.reload("brief-ending", "custom-quicksave-feedback")
  assert(host.control(slot) ~= original and host.control(slot) ~= 0)
  host.update(175)
  host.update(300)
  assert(host.control("leave") ~= 0)
  host.click(stale)
  assert(host.ended() and host.recovery_error() and host.same_primary())
  assert(host.caption("msgbox_title") == "Choose another recovery slot")
  host.click("msgbox_close")

  host.reload("brief-ending", "bad-quicksave-feedback")
  host.click(stale)
  assert(host.ended() and host.recovery_error() and host.same_primary())
  assert(host.caption("msgbox_title") == "Action failed")
  host.click("msgbox_close")
  host.click(slot)
  return nil
end

local function hidden_recovery()
  assert(host.ended(), "Hiding recovery controls interrupted the live ending")
  for slot = 0, 4 do
    assert(not host.exists("recovery_quicksave " .. slot), "The hidden recovery widget registered a control")
  end
  assert(host.same_outcome(), "Hiding recovery controls changed the saved ending")
  assert(host.same_slots(), "Hiding recovery controls changed the available quicksaves")
  host.update(100000)
  host.update(104000)
  host.update(105000)
  assert(host.exists("disavowed_mainmenu"), "Hiding recovery controls removed Return")
  return nil
end

return {
  run = run, check_speed = check_speed, reject_speed = reject_speed,
  hidden_recovery = hidden_recovery, reload_recovery = reload_recovery,
}
