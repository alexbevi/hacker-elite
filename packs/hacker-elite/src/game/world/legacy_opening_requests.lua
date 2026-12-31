-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(count)
  for index = 1, count do
    host.resolve_deadline(index)
    host.apply_request(index)
  end
  return nil
end

return {run = run}
