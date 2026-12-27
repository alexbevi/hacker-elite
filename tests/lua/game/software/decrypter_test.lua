-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:tasks.decrypter"
local max_work = 2147483647

local function cases()
  host.test("required_work", target, "")
  host.test("level_one", target, "")
  host.test("level_two", target, "")
  host.test("level_seven", target, "")
  host.test("fractional_versions", target, "")
  host.test("allocation_boundaries", target, "")
  return nil
end

local function required_work()
  for _, example in ipairs({{0, 0}, {1, 90}, {3, 270}, {65536, 5898240}}) do
    assert(host.required(example[1]) == example[2])
  end
  return nil
end

local function check_advance(required, completed, units, version, level, next_work, outcome)
  host.expect_integer_string("publish", next_work, outcome)
  assert(host.advance(required, completed, units, version, level) == nil)
end

local function per_unit(required, completed, units, version, level)
  local increment = 1
  if version > level then increment = math.floor(version - level) end
  for _ = 1, units do
    completed = completed + increment
    if completed >= required then
      return completed, version >= level and "decrypted" or "failed"
    end
  end
  return completed, "progress"
end

local function check_per_unit(required, completed, units, version, level)
  local work, outcome = per_unit(required, completed, units, version, level)
  check_advance(required, completed, units, version, level, work, outcome)
end

local function check_level(version)
  for _, required in ipairs({0, 90, 270}) do
    for _, completed in ipairs({0, math.max(0, required - 1), required}) do
      for _, level in ipairs({0, 1, 2, 7, 8, max_work}) do
        for _, units in ipairs({0, 1, 13, 89, 90, 91, max_work}) do
          check_per_unit(required, completed, units, version, level)
        end
      end
    end
  end
  return nil
end

local function fractional_versions()
  for _, version in ipairs({0.5, 1.25, 1.5, 2.5, 7.75}) do
    for _, level in ipairs({0, 1, 2, 7, 8}) do
      for _, required in ipairs({0, 90}) do
        check_per_unit(required, 0, 17, version, level)
      end
    end
  end
  return nil
end

local function allocation_boundaries()
  check_advance(5898240, 0, max_work, 7.0, 0, 5898242, "decrypted")
  check_advance(5898240, 0, max_work, 1.0, 7, 5898240, "failed")
  check_advance(max_work, 0, max_work, 1.0, 1, max_work, "decrypted")
  check_advance(90, 89, 1, 7.0, 0, 96, "decrypted")
  check_advance(90, 0, max_work, 1.25, 1, 0, "progress")
  check_advance(0, 0, 1, 1.25, 1, 0, "decrypted")
  return nil
end

return {
  cases = cases,
  required_work = required_work,
  level_one = function() return check_level(1.0) end,
  level_two = function() return check_level(2.0) end,
  level_seven = function() return check_level(7.0) end,
  fractional_versions = fractional_versions,
  allocation_boundaries = allocation_boundaries,
}
