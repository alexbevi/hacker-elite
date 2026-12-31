-- SPDX-License-Identifier: GPL-3.0-or-later

local function apply(prepare)
  for _ = 1, prepare() do
    host.apply_actor_account_effect()
  end
end

return {apply = apply}
