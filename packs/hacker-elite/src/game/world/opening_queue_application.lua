-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(count, needs_deadlines)
  if needs_deadlines then
    host.apply_legacy_requests()
  else
    for index = 1, count do
      host.apply_request(index)
    end
  end
  return nil
end

return {run = run}
