-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:world.agent-rankings"
  host.test("ordering", target, "")
  host.test("outside", target, "")
  host.test("boundary", target, "")
  host.test("replacement", target, "standings")
  return nil
end

local function cohort(scores, player)
  host.stub_count("count", #scores)
  for i, score in ipairs(scores) do
    host.stub_index_integer("score", i - 1, score)
    host.stub_index_flag("player", i - 1, i - 1 == player)
  end
end

local function rows(indices)
  for rank, index in ipairs(indices) do
    host.expect_integers("row", index, rank)
  end
end

local function ordering()
  cohort({-5, 10, -1, 10, -5}, 0)
  rows({3, 1, 2, 4, 0})
  host.open(1)
  return nil
end

local function outside()
  cohort({-10, -5, -5, -5, -5, -5, -5, -5, -5, -5, -5, -5}, 0)
  local function check(rating, bound, sample, rank)
    rows({11, 10, 9, 8, 7, 6, 5, 4, 3, 2})
    if bound then host.expect_draw("draw", bound, sample) end
    host.expect_integers("row", 0, rank)
    host.open(rating)
  end
  check(1, 20, 19, 53)
  check(2, 10, 0, 23)
  check(3, nil, nil, 12)
  return nil
end

local function boundary()
  cohort({2, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0)
  rows({10, 9, 8, 7, 6, 5, 4, 3, 2, 0})
  host.open(1)
  return nil
end

local function replacement()
  cohort({99, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1}, 0)
  rows({10, 9, 8, 7, 6, 5, 4, 3, 2, 1})
  host.expect_integers("row", 0, 77)
  host.open(1)
  return nil
end

return { cases = cases, ordering = ordering, outside = outside, boundary = boundary, replacement = replacement }
