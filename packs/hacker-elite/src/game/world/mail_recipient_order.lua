-- SPDX-License-Identifier: GPL-3.0-or-later

local function actor_tree(count)
  local actors = {}
  for index = 1, count do
    actors[index] = { index = index }
  end
  table.sort(actors, function(a, b)
    local order = host.compare_names(a.index, b.index)
    return order < 0 or (order == 0 and a.index > b.index)
  end)

  -- Raw key order and ascending insertion indices reconstruct the saved tree.
  local stack = {}
  for _, actor in ipairs(actors) do
    while #stack > 0 and stack[#stack].index > actor.index do
      actor.left = table.remove(stack)
    end
    if #stack > 0 then
      stack[#stack].right = actor
    end
    stack[#stack + 1] = actor
  end
  return stack[1]
end

local function order(actor_count, recipient_count)
  local pending = { actor_tree(actor_count) }
  while #pending > 0 do
    local actor = table.remove(pending)
    host.append_recipient(actor.index)
    if actor.right then pending[#pending + 1] = actor.right end
    if actor.left then pending[#pending + 1] = actor.left end
  end

  local legacy = {}
  for index = actor_count + 1, recipient_count do
    legacy[#legacy + 1] = index
  end
  table.sort(legacy, function(a, b) return host.compare_names(a, b) < 0 end)
  for _, index in ipairs(legacy) do
    host.append_recipient(index)
  end
  return nil
end

return { order = order }
