-- SPDX-License-Identifier: GPL-3.0-or-later
local shortcuts = { Space = "back", R = "repay", B = "borrow" }

local function open(operation)
  if operation == "bank.account-overview" then return "balance:balance" end
  return ""
end

local function handle(operation, kind, key, x, y, repeated)
  if kind == "key" and not repeated then return shortcuts[key] or "" end
  return ""
end

return { open = open, handle = handle, compose = function() return "other" end }
