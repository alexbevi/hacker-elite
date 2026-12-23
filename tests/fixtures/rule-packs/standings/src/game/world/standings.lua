-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  local player
  local rank = 1
  for i = host.count() - 1, 0, -1 do
    if host.player(i) then
      player = i
    elseif rank <= 10 then
      host.row(i, rank)
      rank = rank + 1
    end
  end
  host.row(player, 77)
  return nil
end

return { open = open }
