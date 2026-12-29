-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_child_forms", "hacker-elite:high-security-child", "")
  host.test("child_routes", "hacker-elite:high-security-child-route", "")
  return nil
end

local function default_child_forms()
  local forms = {
    criminal = { "userid", "cypher" },
    bank = { "password", "voice", "cypher" },
    mainframe = { "userid", "voice", "cypher" },
    ["lan-main-server"] = { "password", "voice", "cypher" },
    ["lan-authentication"] = { "password", "cypher" },
  }
  for site, adapters in pairs(forms) do
    for _, adapter in ipairs(adapters) do
      assert(host.step_text("handle", site, adapter) == site .. "." .. adapter)
    end
  end
  return nil
end

local function child_routes()
  local choose = host.step_text_with_options
  assert(choose("handle", "criminal", "password", "userid", "cypher", "") == "userid")
  assert(choose("handle", "bank", "password", "password", "voice", "cypher") == "password")
  assert(choose("handle", "mainframe", "password", "userid", "voice", "cypher") == "userid")
  assert(choose("handle", "lan-main-server", "voice", "password", "voice", "cypher") == "voice")
  assert(choose("handle", "lan-authentication", "cypher", "password", "cypher", "") == "cypher")
  assert(choose("handle", "criminal", "voice", "userid", "cypher", "") == "")
  assert(choose("handle", "criminal", "password", "", "", "") == "")
  return nil
end

return { cases = cases, default_child_forms = default_child_forms, child_routes = child_routes }
