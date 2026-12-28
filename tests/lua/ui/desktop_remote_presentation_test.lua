-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("priority", "hacker-elite:desktop-remote-presentation", "")
  return nil
end

local function priority()
  for _, kind in ipairs({
    "challenges", "voice-analysis", "company-contacts", "voice-phone",
    "password", "remote-computer", "public-service", "bank-menu",
  }) do
    assert(host.desktop_remote_first(kind), kind)
  end
  for _, kind in ipairs({
    "", "remote-view", "file-server", "log-screen", "console", "person-record",
    "criminal-record", "stock-market", "account-registration", "bank-transfer",
    "links", "bank-account", "gateway-form", "public-form", "future-page",
  }) do
    assert(not host.desktop_remote_first(kind), kind)
  end
  return nil
end

return { cases = cases, priority = priority }
