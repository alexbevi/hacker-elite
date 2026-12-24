-- SPDX-License-Identifier: GPL-3.0-or-later
local pane = (...).inspection
local key = "hacker-elite:desktop.finance."
local columns = { 10, 65, 160, 230 }

local function frame()
  pane.frame("finance_title", key)
  host.field("finance_balance", 728, 237, 289, 15, "value")
  local function heading(id, field, i)
    local x = 728 + columns[i] - 10
    host.text(id, key .. "heading." .. field, "local-text", x, 267, 1024 - x, 15, "", "")
  end
  heading("finance_acctitle", "number", 1)
  heading("finance_banktitle", "bank", 2)
  heading("finance_balancetitle", "balance", 3)
  host.fill("finance_underline", "TitleText", 728, 282, 289, 1, "", "")
  host.keyed_list(728, 287, 289, 20, 15, 256, "account")
  host.row_style("Background", 0x666666, 0x999999, 217, 0xffffff)
  host.row_tip(key .. "account.tooltip")
end

local function amount(label, field, value)
  host.integer_arg(field, value)
  return host.format(key .. label)
end

local function account(i, previous_count)
  local balance = host.number(i, "balance")
  host.grid_text(amount("account.number", "number", host.number(i, "number")), columns[1], 256, 0, 0)
  host.string_arg("bank", host.bank(i))
  host.grid_text(host.format(key .. "account.bank"), columns[2], 256, 4, 0)
  host.grid_text(amount("account.balance", "balance", balance), columns[3], 256, 4, 0)
  if i > previous_count then return end
  local previous = host.number(i, "previous")
  if previous == -1 or balance == previous then return end

  local label = balance > previous and "delta.positive" or "delta.negative"
  local change = ((balance - previous + 0x80000000) & 0xffffffff) - 0x80000000
  host.grid_text(amount(label, "change", change), columns[4], 256, 5, 0)
end

local function compose(_, _, initial, count, _, _, now, previous_count)
  local split_loading = initial and not host.measured(key .. "loading")
  if initial then
    frame()
    host.refresh_after(0)
  else
    host.caption("finance_balance", amount("total", "balance", host.number(0, "total")), "", 0)
    host.refresh_after(math.min(6000 - now % 1000, 0x100000000 - now))
  end
  for i = 1, count do
    host.grid_row("finance_account " .. (i - 1))
    if not initial then
      account(i, previous_count)
    elseif split_loading then
      for word = 1, #columns do
        host.grid_text(key .. "loading", columns[word], 256, 0, word)
      end
    else
      host.grid_text(key .. "loading", columns[1], 256, 0, 0)
    end
  end
  return "form"
end

local function handle(state, action, current)
  if action ~= "account" then return pane.handle(state, action) end
  host.command(current and "dial" or "select", "")
  return state
end

return { open = pane.open, compose = compose, handle = handle }
