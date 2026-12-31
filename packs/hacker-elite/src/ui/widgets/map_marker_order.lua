-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(count)
  local saved, other = {}, {}
  for i = 1, count do
    local rank = host.link_rank(i)
    if rank > 0 and not host.temporary(i) then
      saved[#saved + 1] = { index = i, rank = rank }
    else
      other[#other + 1] = i
    end
  end

  table.sort(saved, function(a, b) return a.rank < b.rank end)
  for _, marker in ipairs(saved) do host.include(marker.index) end
  for _, index in ipairs(other) do host.include(index) end
  return "ordered"
end

return { select = select }
