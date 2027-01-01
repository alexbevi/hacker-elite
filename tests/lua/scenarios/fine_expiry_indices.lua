-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local function expect(path, expected)
    local actual = host.value("/0/" .. path)
    assert(actual == tostring(expected), path .. " expected " .. tostring(expected) .. " but got " .. actual)
  end

  for index = 0, 2 do expect("missions/" .. index, index + 1) end
  expect("events/0/date", 186399)
  expect("continued/missions/0", 2)
  for index, amount in ipairs({501, 701, 501, 701}) do
    expect("continued/events/" .. (index - 1) .. "/amount", amount)
  end
  expect("continued/events/4/kind", "mission-due-check")
  expect("continued/events/4/date", 272799)
  return nil
end

return {run = run}
