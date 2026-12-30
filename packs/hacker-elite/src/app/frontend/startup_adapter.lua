-- SPDX-License-Identifier: GPL-3.0-or-later

local adapters = {
  login = "login",
  ["onboarding.connect"] = "loading",
}

local function handle(operation)
  return adapters[operation] or "form"
end

return {handle = handle}
