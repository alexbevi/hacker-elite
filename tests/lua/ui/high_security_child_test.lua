-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_child_forms", "hacker-elite:high-security-child", "")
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

return { cases = cases, default_child_forms = default_child_forms }
