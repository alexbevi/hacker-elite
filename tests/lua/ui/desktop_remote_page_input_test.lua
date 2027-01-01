-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routing", "hacker-elite:desktop-remote-page-input", "")
  return nil
end

local function routing()
  local route = host.desktop_remote_page_route
  for _, adapter in ipairs({"bank-menu", "company-contacts"}) do
    assert(route(adapter, "key-down") == "deliver")
    assert(route(adapter, "other") == "")
  end
  assert(route("editable-page", "key-down") == "deliver-refresh")
  assert(route("editable-page", "other") == "deliver-refresh")
  assert(route("page", "other") == "deliver")
  return nil
end

return {cases = cases, routing = routing}
