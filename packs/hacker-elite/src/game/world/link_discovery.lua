-- SPDX-License-Identifier: GPL-3.0-or-later
local function choose_display(source, saved, display)
  if source == "company-phone" then
    return math.max(display, 1)
  end

  assert(source == "company-links" or source == "internic-directory")
  return saved and -1 or 1
end

return {choose_display = choose_display}
