-- SPDX-License-Identifier: GPL-3.0-or-later

local function check()
  local count = host.computer_count()
  assert(count > 0, "The selected mask produced no computers")
  for index = 0, count - 1 do
    assert(host.computer_x(index) >= 297, "Company generation placed a computer on the replacement mask's water")
  end
  return nil
end

return {check = check}
