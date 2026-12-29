-- SPDX-License-Identifier: GPL-3.0-or-later

local entries, first, last

local function open()
  entries, first, last = {}, 1, 0
  return nil
end

local function compose()
  return entries[first] or 0
end

local function take()
  local id = entries[first]
  assert(id, "Console queue is empty")
  entries[first] = nil
  first = first + 1
  if first > last then first, last = 1, 0 end
  return id
end

local function handle(operation, start_id, count, keep_head)
  if operation == "take" then return take() end

  if operation == "front" then
    local held
    if keep_head then held = take() end
    for id = start_id + count - 1, start_id, -1 do
      first = first - 1
      entries[first] = id
    end
    if held then
      first = first - 1
      entries[first] = held
    end
  else
    assert(operation == "back", "Unknown Console queue operation")
    for id = start_id, start_id + count - 1 do
      last = last + 1
      entries[last] = id
    end
  end
  return last - first + 1
end

return { open = open, compose = compose, handle = handle }
