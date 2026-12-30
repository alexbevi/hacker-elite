-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("precedence", "hacker-elite:remote-computer-kind", "")
  return nil
end

local function precedence()
  local function expect(kind, role, a, b, c, d)
    assert(host.step_text_with_options("handle", role, a or "", b or "", c or "", d or "") == kind)
  end
  expect("files", "initialized", "bank", "internal", "files", "plot-personal")
  expect("plot-personal", "initialized", "stock-market", "bank", "plot-personal")
  expect("bank", "initialized", "stock-market", "bank")
  expect("internal", "initialized", "company", "internal")
  expect("test", "initialized", "test")
  expect("stock-market", "initialized", "stock-market")
  expect("", "initialized", "company", "criminal")
  expect("criminal", "unassigned", "mainframe", "social-security", "academic", "criminal")
  expect("academic", "unassigned", "social-security", "academic", "company")
  expect("social-security", "unassigned", "company", "social-security")
  expect("mainframe", "unassigned", "mainframe")
  expect("company", "unassigned", "company")
  expect("internal", "unassigned", "internal")
  expect("test", "unassigned", "test")
  expect("lan-main-server", "unassigned", "lan-main-server")
  expect("", "unassigned")
  return nil
end

return {cases = cases, precedence = precedence}
