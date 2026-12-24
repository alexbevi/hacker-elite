-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "overview"
end

local function compose(_, _, initial, count)
  if initial then
    host.close_sound("close.wav", 45)
    host.text("dismiss_finance", "hacker-elite:desktop.finance.title", "button", 740, 190, 130, 18, "back", "")
    host.keyed_list(740, 225, 180, 25, 18, 256, "inspect")
    host.row_style("Background", 0x003344, 0x448899, 200, 0x11ff00)
  end
  for i = 1, count do
    local id = initial and "waiting" or "my_account"
    host.grid_row(i == 1 and id or "other_" .. i)
    if not initial then
      host.integer_arg("balance", host.number(i, "balance"))
      host.grid_text(host.format("hacker-elite:desktop.finance.account.balance"), 5, 160, 0, 0)
    end
  end
  host.refresh_after(initial and 100 or 350)
  return "form"
end

local function handle(state, action)
  if action ~= "back" and action ~= "inspect" then return "" end
  host.command("close", "")
  return state
end

return { open = open, compose = compose, handle = handle }
