-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_, candidate_count)
  for index = 1, candidate_count do
    host.capture(index)
  end
  return nil
end

return { select = select }
