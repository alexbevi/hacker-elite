-- SPDX-License-Identifier: GPL-3.0-or-later
local title, total, first = "finance_title", "finance_balance", "finance_account 0"
local dial = "dialler.number"

local function click(id)
  host.mouse(id, false)
end

local function tick(ms)
  host.tick(ms)
  local why = host.diagnostic()
  assert(why == "", why)
end

local function poll()
  local remote = host.control("linksscreen_link 0")
  local header = host.control("hud_date")
  local outside, icon = host.rgb(20, 20), host.rgb(145, 730)
  click("hud_finance")
  assert(host.caption(title) == "FINANCIAL")
  assert(host.bounds(title, "x") == 728 and host.bounds(title, "y") == 190)
  assert(host.bounds(title, "w") == 289 and host.bounds(title, "h") == 15)
  assert(host.caption(first) == "Logging on..." and host.caption(total) == "")
  assert(host.rgb(20, 20) == outside and host.rgb(145, 730) ~= icon)
  assert(host.control("linksscreen_link 0") == remote and host.control("hud_date") == header)
  local row = host.control(first)
  local label = host.account() .. "    " .. host.bank() .. "    "
  local function expect(amount)
    assert(host.caption(first) == label .. amount, host.caption(first))
    assert(host.control(first) == row)
  end
  local function balance(value, elapsed)
    host.set_balance(value)
    tick(elapsed)
  end
  tick(1)
  expect("3000c")
  assert(host.caption(total) == "Balance : 3000 credits")
  balance(3500, 5997)
  expect("3000c")
  tick(1)
  expect("3500c     (+500c)")
  tick(6000)
  expect("3500c")
  balance(-1, 6000)
  balance(4000, 6000)
  expect("4000c")
  balance(-2147483648, 6000)
  balance(2147483647, 6000)
  expect("2147483647c     (+-1c)")
  balance(-2147483648, 6000)
  expect("-2147483648c     (1c)")
  host.set_speed(0)
  balance(50, 56000)
  expect("-2147483648c     (1c)")
  host.set_speed(4)
  tick(1)
  assert(host.contains(host.caption(first), label .. "50c"))
  tick(0xffffffff - 99001)
  balance(75, 1)
  expect("75c     (+25c)")
  click(first)
  assert(not host.modal() and not host.connected() and host.route_size() == 1)
  assert(host.preloads() == 9)
  local keypad = host.control(dial)
  local old = host.control(title)
  click(title)
  assert(not host.exists(title) and host.control(dial) == keypad)
  assert(host.control("linksscreen_link 0") == remote)
  host.expect_close(25)
  host.activate_retired(old)
  host.activate_retired(row)
  assert(host.silent() and not host.modal())
  host.set_balance(3000)
  host.set_speed(1)
  return nil
end

local function transitions()
  local loading = host.caption(first)
  tick(5999)
  assert(host.caption(first) == loading)
  host.set_speed(1)
  tick(1)
  assert(host.contains(host.caption(first), "3000c"))
  click("hud_finance")
  assert(not host.exists(title))
  host.expect_close(25)
  click("hud_finance")
  click("worldmap_smallmap")
  assert(not host.exists(title) and host.exists("worldmap_largemap"))
  host.expect_close(25)
  click("hud_finance")
  assert(host.exists(title) and host.exists("worldmap_largemap"))
  click("worldmap_close")
  host.silent()
  local pane = host.control(title)
  click("linksscreen_link 1")
  for i = 1, 10 do tick(110) end
  assert(host.connected() and host.exists("publicserver_message") and host.control(title) == pane)
  return nil
end

local function accounts(expected)
  local second, third = "finance_account 1", "finance_account 2"
  assert(host.bounds(second, "y") == 307 and host.bounds(third, "y") == 327)
  assert(host.contains(host.caption(first), "    50c"))
  assert(host.contains(host.caption(second), "    3000c"))
  assert(host.contains(host.caption(third), "    700c"))
  assert(host.caption(total) == "Balance : " .. expected .. " credits")
  local function selected(y, other)
    assert(host.rgb(735, y) >> 16 > 50 and host.rgb(735, other) == host.color("Background"))
  end
  selected(314, 294)
  click(first)
  assert(host.account() == -17 and not host.exists(dial))
  assert(not host.connected() and host.route_size() == 1)
  selected(294, 314)
  return nil
end

local function retained()
  click(first)
  local keypad = host.control(dial)
  click("finance_account 1")
  assert(host.control(dial) == keypad)
  return nil
end

local function replacement()
  assert(not host.exists(title) and host.exists("dismiss_finance"))
  local waiting = host.control("waiting")
  assert(host.bounds("waiting", "x") == 740)
  tick(99)
  assert(host.caption("waiting") == "")
  tick(1)
  assert(host.caption("my_account") == "3000c")
  host.set_balance(4100)
  tick(349)
  assert(host.caption("my_account") == "3000c")
  tick(1)
  assert(host.caption("my_account") == "4100c")
  host.activate_retired(waiting)
  tick(0)
  assert(not host.exists(dial) and host.exists("dismiss_finance") and host.silent())
  click("my_account")
  host.expect_close(45)
  assert(not host.exists("my_account"))
  return nil
end

local function reload_manifest(name)
  host.select_manifest("alternate-finance", name)
  host.key("F5", false)
end

local function animation_reload()
  local caption = "animation_probe"
  local remote = host.control("linksscreen_link 0")
  host.set_speed(0)
  local before = host.record()

  reload_manifest("animation-default")
  local initial = host.caption(caption)
  tick(1200)
  assert(initial ~= "FINANCIAL" and host.caption(caption) == initial)

  reload_manifest("animation-paused")
  local retained = host.control(caption)
  local row = host.control("my_account")
  tick(450)
  local partial = host.caption(caption)
  assert(#partial > #initial and partial ~= "FINANCIAL", partial)

  reload_manifest("animation-invalid")
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Finance animation policy must return a boolean"), rejected)
  assert(host.control(caption) == retained and host.caption(caption) == partial)
  assert(host.control("my_account") == row and host.control("linksscreen_link 0") == remote)
  host.dismiss()
  tick(1200)
  assert(host.caption(caption) == "FINANCIAL" and host.control(caption) == retained)
  assert(host.record() == before)
  host.set_speed(1)
end

local function reload()
  tick(1)
  assert(host.caption(total) == "Balance : 3000 credits")
  local remote = host.control("linksscreen_link 0")
  local old, row = host.control(title), host.control(first)
  local account, bank = host.account(), host.bank()

  reload_manifest("invalid")
  local error = host.diagnostic()
  assert(host.modal() and host.contains(error, "Rejected Finance balance refresh"), error)
  assert(host.control(title) == old and host.control(first) == row)
  assert(host.caption(total) == "Balance : 3000 credits")
  assert(not host.exists("partial_finance") and not host.exists("partial_account 1"))
  host.dismiss()
  host.set_balance(3200)
  tick(6000)
  assert(host.control(first) == row and host.caption(total) == "Balance : 3200 credits")

  host.down(title)
  reload_manifest("replacement")
  assert(host.diagnostic() == "" and not host.exists(title))
  assert(host.caption("my_account") == "3200c" and not host.exists("waiting"))
  assert(host.control("linksscreen_link 0") == remote and host.account() == account and host.bank() == bank)
  click("my_account")
  host.activate_retired(old)
  assert(host.exists("dismiss_finance") and not host.exists(dial) and host.silent())

  host.set_speed(0)
  host.set_balance(4100)
  tick(500)
  assert(host.caption("my_account") == "3200c")
  host.set_speed(1)
  tick(1)
  assert(host.caption("my_account") == "4100c")

  host.set_speed(0)
  reload_manifest("paused-poll")
  assert(not host.modal() and host.diagnostic() == "")
  local polling_row = host.control("my_account")
  host.set_balance(4200)
  tick(349)
  assert(host.caption("my_account") == "4100c")
  tick(1)
  assert(host.control("my_account") == polling_row and host.caption("my_account") == "4200c")

  reload_manifest("invalid-poll")
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "View poll policy must return a boolean"), rejected)
  assert(host.control("my_account") == polling_row and host.caption("my_account") == "4200c")
  host.dismiss()
  host.set_balance(4100)
  tick(350)
  assert(host.control("my_account") == polling_row and host.caption("my_account") == "4100c")
  host.set_speed(1)

  click("my_account")
  host.expect_close(45)
  assert(not host.exists("my_account") and not host.exists(dial))
  assert(host.control("linksscreen_link 0") == remote)
  click("hud_finance")
  assert(host.exists("waiting") and not host.exists(title))
  tick(100)
  assert(host.caption("my_account") == "4100c")

  animation_reload()
  reload_manifest("original")
  assert(host.caption(total) == "Balance : 4100 credits")
  click(title)
  host.expect_close(25)
  assert(host.control("linksscreen_link 0") == remote and not host.exists(title))
  return nil
end

local function selected_form()
  local chosen, reloaded = "selected_finance_title", "reloaded_finance_title"
  assert(host.exists(chosen) and not host.exists(title))
  tick(1)
  local original_account, original_bank = host.account(), host.bank()
  local remote, old = host.control("linksscreen_link 0"), host.control(chosen)

  local function choose_manifest(name)
    host.select_manifest("finance-selected", name)
    host.key("F5", false)
  end
  choose_manifest("wrong-source")
  assert(host.modal() and host.contains(host.diagnostic(), "not registered for this snapshot"))
  assert(host.control(chosen) == old and host.control("linksscreen_link 0") == remote)
  assert(host.account() == original_account and host.bank() == original_bank)
  host.dismiss()

  choose_manifest("invalid")
  local error = host.diagnostic()
  assert(host.modal() and host.contains(error, "Rejected Finance balance refresh"), error)
  assert(host.control(chosen) == old and not host.exists("partial_finance"))
  assert(host.account() == original_account and host.bank() == original_bank)
  host.dismiss()

  choose_manifest("reloaded")
  assert(host.diagnostic() == "" and host.exists(reloaded))
  assert(not host.exists(chosen) and not host.exists(title))
  assert(host.control("linksscreen_link 0") == remote)
  assert(host.account() == original_account and host.bank() == original_bank)
  local old_row = host.control(first)
  choose_manifest("reordered")
  local diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  local reordered = host.control(first)
  assert(reordered ~= old_row and host.control("linksscreen_link 0") == remote)
  assert(host.contains(host.caption(first), "700c"))
  assert(host.contains(host.caption("finance_account 1"), "50c"))
  assert(host.contains(host.caption("finance_account 2"), "3000c"))
  assert(host.rgb(735, 334) >> 16 > 50 and host.rgb(735, 314) == host.color("Background"))
  host.activate_retired(old_row)
  tick(1)
  assert(host.account() == original_account and host.bank() == original_bank)

  choose_manifest("bad-order")
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Duplicate Finance account row"), diagnostic)
  assert(host.control(first) == reordered and host.contains(host.caption(first), "700c"))
  assert(host.account() == original_account and host.bank() == original_bank)
  host.dismiss()

  click(first)
  tick(1)
  assert(host.account() == -17 and host.bank() ~= original_bank)
  assert(host.rgb(735, 294) >> 16 > 50 and host.rgb(735, 334) == host.color("Background"))
  assert(not host.exists(dial) and not host.connected())
  return nil
end

local function capacity()
  local last = "finance_account 255"
  local control = host.control(last)
  assert(host.bounds(last, "y") == 5387 and not host.exists("finance_account 256"))
  tick(1)
  assert(host.caption(total) == "Balance : 4003 credits")
  assert(host.control(last) == control and host.contains(host.caption(last), "    1c"))
  click(title)
  assert(not host.exists(last))
  return nil
end

local function rejected()
  local current = host.account()
  local row = host.control(first)
  click(first)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.account() == current and host.control(first) == row)
  assert(host.caption(first) == "Logging on..." and host.caption(total) == "")
  assert(not host.exists(dial) and host.silent())
  return nil
end

local function scheduled_refresh(defer)
  tick(1)
  local pane, row, caption = host.control(title), host.control(first), host.caption(total)
  local loan = host.loan()
  host.interest_due()
  host.tick(1)
  local why = host.diagnostic()
  if defer then
    assert(host.loan() > loan and not host.modal() and why == "", why)
  else
    assert(host.modal() and host.contains(why, "Rejected scheduled Finance refresh"), why)
    assert(host.loan() == loan and host.world_unchanged())
  end
  assert(host.control(title) == pane and host.control(first) == row and host.caption(total) == caption)
  assert(host.save_unchanged())
  return nil
end

return {
  rejected = rejected, capacity = capacity, selected_form = selected_form,
  poll = poll, transitions = transitions, retained = retained, replacement = replacement, reload = reload,
  scheduled_deferred = function() return scheduled_refresh(true) end,
  scheduled_rejected = function() return scheduled_refresh(false) end,
  linked = function() return accounts(3750) end,
  custom_total = function() return accounts(7777) end,
}
