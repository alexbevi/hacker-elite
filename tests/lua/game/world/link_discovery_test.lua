-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:world.link-discovery"
  host.test("remote_lists", target, "")
  host.test("company_phone", target, "")
  return nil
end

local function remote_lists()
  for _, source in ipairs({"company-links", "internic-directory"}) do
    assert(host.choose_display(source, false, 0) == 1)
    assert(host.choose_display(source, false, 2) == 1)
    assert(host.choose_display(source, true, 0) == -1)
    assert(host.choose_display(source, true, 2) == -1)
  end
  return nil
end

local function company_phone()
  assert(host.choose_display("company-phone", false, 0) == 1)
  assert(host.choose_display("company-phone", false, 2) == 2)
  assert(host.choose_display("company-phone", true, 0) == 1)
  assert(host.choose_display("company-phone", true, 1) == 1)
  assert(host.choose_display("company-phone", true, 2) == 2)
  return nil
end

return {cases = cases, remote_lists = remote_lists, company_phone = company_phone}
