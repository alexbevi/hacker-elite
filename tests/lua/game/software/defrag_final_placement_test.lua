-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("first_fit", "hacker-elite:files.defrag-final-placement", "")
  host.test("no_fit", "hacker-elite:files.defrag-final-placement", "")
  return nil
end

local function first_fit()
  host.stub_index_integer("free_size", 1, 1)
  host.stub_index_integer("free_size", 2, 3)
  host.stub_index_integer("free_size", 3, 4)
  assert(host.choose(1, 3) == 1)
  assert(host.choose(3, 3) == 2)
  assert(host.choose(4, 3) == 3)
  return nil
end

local function no_fit()
  host.stub_index_integer("free_size", 1, 1)
  host.stub_index_integer("free_size", 2, 3)
  assert(host.choose(4, 2) == 0)
  assert(host.choose(1, 0) == 0)
  return nil
end

return { cases = cases, first_fit = first_fit, no_fit = no_fit }
