-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_form", "hacker-elite:disconnect-notice", "")
  return nil
end

local function default_form()
  for _, source in ipairs({ "manual", "remote" }) do
    assert(host.disconnect_notice(source, false) == "gateway.disconnected")
    assert(host.disconnect_notice(source, true) == "gateway.disconnected")
  end
  return nil
end

return { cases = cases, default_form = default_form }
