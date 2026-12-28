-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(visit_limit)
  local index = 0
  for _ = 1, visit_limit do
    index = host.dispatch_next(index)
    if index == 0 then break end
  end
  return nil
end

return { run = run }
