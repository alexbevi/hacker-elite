-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_presenter(_, _, _, offered)
  return offered or ""
end

return { select = select_presenter }
