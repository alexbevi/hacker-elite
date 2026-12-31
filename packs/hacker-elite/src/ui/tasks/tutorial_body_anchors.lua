-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.follow_body_bottom("next")
  return nil
end

return {select = select}
