-- SPDX-License-Identifier: GPL-3.0-or-later

local function second_pass(remaining_before, remaining_after)
  return remaining_before ~= remaining_after
end

return { second_pass = second_pass }
