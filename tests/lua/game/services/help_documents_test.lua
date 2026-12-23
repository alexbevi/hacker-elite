-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:services.help-documents"
  host.test("receipts", target, "")
  host.test("unavailable", target, "")
  return nil
end

local function receipts()
  for _, topic in ipairs({"tools", "connection", "passwords", "files", "tracks", "missions"}) do
    local id = "getting-started." .. topic
    local key = "hacker-elite:remote.help." .. id
    assert(host.lookup(id, "subject") == key .. ".subtitle", "wrong subject for " .. id)
    assert(host.lookup(id, "body") == key .. ".body", "wrong body for " .. id)
  end
  return nil
end

local function unavailable()
  for _, id in ipairs({"root", "getting-started.introduction", "security.proxy", "getting-started.tools.body",
                        "hacker-elite:remote.help.getting-started.tools.subtitle", ""}) do
    assert(host.lookup(id, "subject") == "", "unexpected mail subject for " .. id)
    assert(host.lookup(id, "body") == "", "unexpected mail body for " .. id)
  end
  return nil
end

return {
  cases = cases,
  receipts = receipts,
  unavailable = unavailable
}
