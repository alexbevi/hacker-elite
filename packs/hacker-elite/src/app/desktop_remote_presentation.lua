-- SPDX-License-Identifier: GPL-3.0-or-later

local before_lan = {
  ["challenges"] = true,
  ["voice-analysis"] = true,
  ["company-contacts"] = true,
  ["voice-phone"] = true,
  ["password"] = true,
  ["remote-computer"] = true,
  ["public-service"] = true,
  ["bank-menu"] = true,
}

local function remote_first(kind)
  return before_lan[kind] == true
end

return { remote_first = remote_first }
