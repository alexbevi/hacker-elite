-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local behavior = "hacker-elite:world.legacy-campaign-faction"
  host.test("saved_names_and_side_selection", behavior, "")
  host.test("replacement_owns_alignment", behavior, "legacy-campaign-faction")
  return nil
end

local function saved_names_and_side_selection()
  assert(host.name(false, 0) == "unknown")
  assert(host.name(true, 0) == "unaligned")
  assert(host.name(true, 7) == "unknown")
  assert(host.name(true, host.alignment("arc")) == "arc")
  assert(host.name(true, host.alignment("arunmor")) == "arunmor")
  assert(host.alignment("arc") == -1 and host.alignment("arunmor") == 1)
  return nil
end

local function replacement_owns_alignment()
  assert(host.name(true, 0) == "unknown")
  assert(host.name(true, host.alignment("archive")) == "archive")
  assert(host.alignment("archive") == 7)
  return nil
end

return {
  cases = cases,
  saved_names_and_side_selection = saved_names_and_side_selection,
  replacement_owns_alignment = replacement_owns_alignment,
}
