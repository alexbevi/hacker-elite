-- SPDX-License-Identifier: GPL-3.0-or-later

local function retire_at(_kind, _outcome, completed_second)
  return completed_second + 3
end

return { retire_at = retire_at }
