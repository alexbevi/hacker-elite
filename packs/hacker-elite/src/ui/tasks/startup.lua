-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_title, _has_previous, opens_directory)
  if opens_directory then
    host.command("open-directory", "")
  end
  return "keep-selection"
end

return {handle = handle}
