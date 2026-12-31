-- SPDX-License-Identifier: GPL-3.0-or-later

local function apply(prepare)
  for _ = 1, prepare() do
    host.apply_recent_hack_update()
  end
end

return {apply = apply}
