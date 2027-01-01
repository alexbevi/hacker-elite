-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(count)
  for index = 1, count do
    host.apply_loan(index)
    host.deliver_receipt(index)
  end
  return nil
end

return {run = run}
