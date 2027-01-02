-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(category, count)
  for index = 1, count do
    if host.offer_category(index) == category then
      host.include_offer(index)
    end
  end
  return "rows"
end

return {select = select}
