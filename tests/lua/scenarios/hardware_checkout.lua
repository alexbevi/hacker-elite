-- SPDX-License-Identifier: GPL-3.0-or-later

local category_prefix = "hardware_market_category_"
local purchase = "hardware_market_order"
local back = "hardware_market_back"

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function check_selector()
  local menu = "hardware_market_menu"
  for _, category in ipairs({
    {"cpu", 80, 180}, {"memory", 280, 180}, {"modem", 80, 230}, {"security", 280, 230},
  }) do
    local id = category_prefix .. category[1]
    assert(host.bounds(id, "x") == category[2] and host.bounds(id, "y") == category[3])
  end
  assert(host.bounds(menu, "x") == 280 and host.bounds(menu, "y") == 320)
  assert(not host.exists(purchase) and not host.exists("hardware_market_cpu_60"))
end

local function order(category, amount, price)
  local count, balance = host.pending(), host.balance()
  click(category_prefix .. category)
  click(purchase)
  assert(host.balance() == balance and host.pending() == count, "A new category retained the selected offer")

  click("hardware_market_" .. category .. "_" .. amount)
  click(purchase)
  assert(host.balance() == balance - price and host.pending() == count + 2,
    "Order failed to charge once and queue both stages")
  click(back)
  check_selector()
end

local function check_queue(date, warning_delay, install_delay, count)
  assert(host.pending() == count * 2)
  for warning = 0, count - 1 do
    local install = warning + count
    assert(host.event_id(warning) == "hacker-elite:hardware-warning")
    assert(host.event_id(install) == "hacker-elite:hardware-install")
    assert(host.event_date(warning) == date + warning_delay)
    assert(host.event_date(install) == date + install_delay)
    assert(host.event_order(warning) == host.event_order(install), "Warning and installation captured different orders")
  end
end

local function reload_rows(name)
  host.select_manifest("parts", name)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
end

local function reject_duplicate_rows()
  local before = host.record()
  reload_rows("duplicate-rows")
  click(category_prefix .. "cpu")
  assert(host.modal() and host.contains(host.diagnostic(), "Duplicate hardware offer"))
  assert(host.record() == before and host.exists(category_prefix .. "cpu") and not host.exists(purchase))
  click("msgbox_close")

end

local function direct_purchase()
  local before, balance, count = host.record(), host.balance(), host.pending()
  reload_rows("direct-purchase")
  click(category_prefix .. "cpu")
  assert(host.bounds("hardware_market_cpu_309", "y") < host.bounds("hardware_market_cpu_60", "y"))
  assert(not host.exists("hardware_market_cpu_200") and host.record() == before)
  click(purchase)
  assert(host.modal() and host.contains(host.diagnostic(), "Purchase requires a visible or selected hardware offer"))
  assert(host.record() == before, "A hidden row changed the world")
  click("msgbox_close")

  click("hardware_market_cpu_60")
  local diagnostic = host.diagnostic()
  assert(host.balance() == balance - 777 and host.pending() == count + 2,
    "Direct purchase lost the offer price or either queued stage: " .. diagnostic)
  click(back)
  check_selector()
end

local function run()
  local custom, gateway, date = host.custom(), host.gateway(), host.date()
  if custom then
    reject_duplicate_rows()
    direct_purchase()
  else
    order("cpu", 60, 1000)
    host.prepare_purchase("cpu", 80)
    order("memory", 8, 3000)
    local memory_ordered = host.record()
    assert(not host.commit_purchase() and host.record() == memory_ordered, "Stale order replaced a competing purchase")
    order("memory", 8, 3000)
    order("modem", 2, 2000)
    order("security", 2, 10000)
    order("security", 1, 20000)
    order("security", 2, 10000)

    local before = host.record()
    click(category_prefix .. "cpu")
    click("hardware_market_cpu_200")
    click(purchase)
    assert(host.record() == before, "Insufficient credit changed the world")
    click(back)
    check_selector()
  end
  assert(host.gateway() == gateway, "Checkout installed hardware prematurely")
  if custom then
    check_queue(date, 60, 90, 1)
    reload_rows("original")
  else
    check_queue(date, 48600, 50400, 7)
  end

  click("hardware_market_menu")
  assert(host.exists("menuscreentext 3 7 128.185.0.8") and not host.exists(purchase))
  assert(host.diagnostic() == "")
  return nil
end

return {run = run}
