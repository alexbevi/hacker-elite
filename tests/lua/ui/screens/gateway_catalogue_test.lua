-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:gateway-catalogue"
  host.test("navigation", target, "")
  host.test("selection", target, "")
  host.test("confirmation", target, "")
  return nil
end

local function navigation()
  local page = host.open()
  assert(host.review(page, "escape", false, 0, 10, 1, 0, 3750, 3000, "", false) == "")
  assert(host.review(page, "return", true, 0, 10, 1, 0, 3750, 3000, "", false) == "")
  assert(host.review(page, "close", false, 0, 10, 1, 0, 3750, 3000, "", false) == page)
  assert(host.command() == "close")
  assert(host.review(page, "escape", true, 0, 10, 1, 0, 3750, 3000, "review", false) == page)
  assert(host.command() == "close")
  return nil
end

local function selection()
  local page = host.open()
  for _, installed in ipairs({0, 4}) do
    local result = host.review(page, "catalogue-opening", true, installed, 12, 0, 0, 0, 3000, "", false)
    assert(result == page and host.command() == "select-initial" and host.argument() == tostring(installed))
  end
  local scrolled = host.review(page, "scroll", true, 5, 12, 1, 0, 3750, 3000, "", false)
  assert(scrolled == "2" and host.command() == "")
  assert(host.review(scrolled, "select", true, 10, 12, 1, 2, 3750, 3000, "", false) == scrolled)
  assert(host.command() == "inspect" and host.argument() == "12")
  assert(host.review(page, "select", true, 1, 10, 1, 2, 3750, 3000, "", false) == page)
  assert(host.command() == "inspect" and host.argument() == "3")
  assert(host.review(page, "upgrade", true, 0, 10, 0, 2, 0, 3000, "", false) == "")
  return nil
end

local function confirmation()
  local page = host.open()
  local function act(action, mode, quote, pending)
    return host.review(page, action, true, 0, 10, 1, 0, quote, 3000, mode, pending == true)
  end
  assert(act("refresh", "", 3000) == page and host.command() == "")
  assert(act("refresh", "review", 3000) == "" and host.command() == "")
  assert(act("upgrade", "", 3001) == "")
  assert(act("proceed", "", 3000) == "")
  for _, price in ipairs({3000, 0, -1000}) do
    assert(act("upgrade", "", price) == page and host.command() == "review")
    assert(act("proceed", "review", price) == page and host.command() == "purchase")
  end
  assert(act("upgrade", "", 3000, true) == page and host.command() == "show-pending")
  assert(act("upgrade", "", 3001, true) == "" and host.command() == "")
  assert(act("purchase-pending", "review", 3000) == page and host.command() == "show-pending")
  assert(act("purchase-pending", "", 3000) == "" and host.command() == "")
  assert(act("proceed", "pending", 0) == "")
  assert(act("cancel", "pending", 0) == page and host.command() == "cancel")
  assert(act("cancel", "review", 0) == page and host.command() == "cancel")
  return nil
end

return { cases = cases, navigation = navigation, selection = selection, confirmation = confirmation }
