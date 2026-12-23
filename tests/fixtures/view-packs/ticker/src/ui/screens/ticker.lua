-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "ticker"
end

local function handle(state, action, detail, offset, count, trading)
  if detail and trading and action == "order" then host.command("buy", "") end
  return state
end

local function compose(state, address, initial, count, selected, changed, detail, offset, trading, year, month)
  if not detail then
    assert(host.search(1, 3) == 15 and offset == 14 and host.company(offset) == "Market Fixture 115")
    host.region("query", 100, 100, 220, 24, "edit", "")
    host.editor("filter", "query", "boxed")
    host.inputs("", "submit")
    host.text("submit", "hacker-elite:stock-market.filter", "button", 100, 140, 100, 24, "apply", "")
  else
    assert(month == 0 and host.price(0, month) == 91)
    host.text("ticker", "hacker-elite:stock-market.title", "title", 100, 100, 230, 26, "", "")
    if trading then
      assert(host.fact(0, "shares") == 10, "Rejected proposed holding")
      host.text("order", "hacker-elite:stock-market.buy", "button", 100, 140, 160, 24, "order", "")
    end
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
