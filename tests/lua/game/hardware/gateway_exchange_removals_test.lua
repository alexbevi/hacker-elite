-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:gateway.exchange-removals"
local catalog = "hacker-elite:gateway.exchange."

local function cases()
  host.test("joins_catalog_labels", target, "")
  host.test("omits_leading_empty_labels", target, "")
  return nil
end

local function label(index, kind, key, text)
  host.stub_index_string("item_kind", index, kind)
  host.expect_index_key_text("item_label", index, key, text)
end

local function joins_catalog_labels()
  label(1, "cpu", "hacker-elite:gateway.exchange.removed.cpu", "CPU #1")
  label(2, "memory", "hacker-elite:gateway.exchange.removed.memory", "Memory")
  label(3, "security", "", "Security device")
  host.expect_four_strings("removal_notice", catalog .. "sender",
    catalog .. "removed.subject", catalog .. "removed.body", "CPU #1\nMemory\nSecurity device")
  assert(host.compose_notice(3) == nil)
  return nil
end

local function omits_leading_empty_labels()
  label(1, "security", "", "")
  label(2, "security", "", "Device")
  label(3, "security", "", "")
  host.expect_four_strings("removal_notice", catalog .. "sender",
    catalog .. "removed.subject", catalog .. "removed.body", "Device\n")
  assert(host.compose_notice(3) == nil)
  host.expect_index_key_text("item_label", 1, "", "")
  assert(host.compose_notice(1) == nil)
  return nil
end

return {
  cases = cases,
  joins_catalog_labels = joins_catalog_labels,
  omits_leading_empty_labels = omits_leading_empty_labels,
}
