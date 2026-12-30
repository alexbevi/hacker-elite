-- SPDX-License-Identifier: GPL-3.0-or-later

local policies = {
  dialog = "hacker-elite:gateway-dialog-destination",
  open = "hacker-elite:gateway-open-destination",
  tutorial = "hacker-elite:gateway-tutorial-destination",
}

local function select_policy(request)
  return policies[request] or ""
end

return {select = select_policy}
