-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare(_title, _has_previous, opens_directory)
  if opens_directory then
    host.open_directory()
  end
  return "keep-selection"
end

return {prepare = prepare}
