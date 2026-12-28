-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.mail-recipient-order"
  host.test("actor_tree_then_legacy", target, "")
  host.test("legacy_without_actors", target, "")
  return nil
end

local function check_order(actor_count, player, ranks, expected)
  for a, first in ipairs(ranks) do
    for b, second in ipairs(ranks) do
      local comparison = first == second and 0 or (first < second and -1 or 1)
      host.stub_binary_integer("compare_names", a, b, comparison)
    end
  end
  for _, index in ipairs(expected) do
    host.expect_integer("append_recipient", index)
  end
  return host.order(actor_count, #ranks, player)
end

local function actor_tree_then_legacy()
  return check_order(8, 5, {4, 2, 6, 1, 3, 5, 7, 2, 10, 9, 8}, {1, 2, 4, 8, 5, 3, 6, 7, 11, 10, 9})
end

local function legacy_without_actors()
  return check_order(0, 0, {2, 4, 1, 3}, {3, 1, 4, 2})
end

return {
  cases = cases,
  actor_tree_then_legacy = actor_tree_then_legacy,
  legacy_without_actors = legacy_without_actors,
}
