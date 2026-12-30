-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("precedence", "hacker-elite:desktop-dial-site", "")
  return nil
end

local function precedence()
  local function expect(site, gateway, phone, remote, service, server)
    assert(host.step_text_with_options("handle", gateway, phone, server, remote, service) == site)
  end
  expect("gateway", "gateway", "phone", "files", "lan-router", "public-server")
  expect("phone", "", "phone", "files", "lan-router", "public-server")
  expect("files", "", "", "files", "lan-router", "public-server")
  expect("internic", "", "", "", "internic", "public-server")
  expect("bank", "", "", "bank", "bank", "")
  expect("public-server", "", "", "", "", "public-server")
  expect("", "", "", "", "", "")
  return nil
end

return {cases = cases, precedence = precedence}
