-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("precedence", "hacker-elite:public-service-kind", "")
  return nil
end

local function precedence()
  local function expect(key, bank, role, legacy_internic, legacy_bank, a, b, c, d)
    assert(host.step_text_choices("handle", bank, role, legacy_internic, legacy_bank,
      a or "", b or "", c or "", d or "") == key)
  end
  expect("bank", "bank", "internic", "", "", "fixed-notice")
  expect("bank", "bank", "other", "", "", "company-public")
  expect("stock-market", "", "stock-market", "", "", "fixed-notice")
  expect("", "", "other", "", "", "company-public")
  expect("internic", "", "", "internic", "bank", "andromeda")
  expect("bank", "", "", "", "bank", "lan-router")
  expect("fixed-notice", "", "", "", "", "plot-personal", "fixed-notice", "company-public")
  expect("plot-personal", "", "", "", "", "andromeda", "plot-personal")
  expect("andromeda", "", "", "", "", "access-terminal", "andromeda")
  expect("lan-router", "", "", "", "", "company-public", "access-terminal", "lan-router")
  expect("access-terminal", "", "", "", "", "company-public", "access-terminal")
  expect("company-public", "", "", "", "", "company-public")
  expect("", "", "", "", "", "")
  return nil
end

return {cases = cases, precedence = precedence}
