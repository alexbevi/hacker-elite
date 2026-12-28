-- SPDX-License-Identifier: GPL-3.0-or-later

local function position(date, count)
  for index = 1, count do
    local queued = host.queued_date(index)
    if queued > date or (queued == date and not host.queued_first_on_tie(index)) then
      return index
    end
  end
  return count + 1
end

return {position = position}
