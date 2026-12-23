-- SPDX-License-Identifier: GPL-3.0-or-later
local function ahead(a, b)
  if a.score == b.score then return a.index > b.index end
  return a.score > b.score
end

local function outside_rank(position, rating)
  local index = position - 1
  if rating == 1 then return index * 3 + host.draw(20) + 1 end
  if rating == 2 then return index * 2 + host.draw(10) + 1 end
  return position
end

local function open(player_rating)
  local cohort = {}
  for index = 0, host.count() - 1 do
    cohort[#cohort + 1] = {index = index, score = host.score(index)}
  end
  table.sort(cohort, ahead)

  for position, agent in ipairs(cohort) do
    if position <= 10 then
      host.row(agent.index, position)
    elseif host.player(agent.index) then
      host.row(agent.index, outside_rank(position, player_rating))
      break
    end
  end
  return nil
end

return { open = open }
