-- SPDX-License-Identifier: GPL-3.0-or-later
local function choose_display(source, saved, display)
  if source == "internic-directory" then
    assert(saved and display == 0)
    return 2
  end
  assert(source == "company-phone" and not saved)
  if display == 2 then return 3 end
  return 2
end

return {choose_display = choose_display}
