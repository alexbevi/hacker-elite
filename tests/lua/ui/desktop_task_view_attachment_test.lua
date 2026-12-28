-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("lifecycle", "hacker-elite:desktop-task-attachment-lifecycle", "")
  host.test("attachment", "hacker-elite:desktop-task-view-attachment", "")
  return nil
end

local function attachment()
  local attach = host.desktop_task_attachment
  for _, kind in ipairs({"remote-computer", "challenges"}) do
    assert(attach(kind, "connection", "") == "clear")
    assert(attach(kind, "navigation", "") == "attach")
  end
  assert(attach("password", "connection", "") == "attach")
  assert(attach("remote-computer", "world", "") == "keep")
  assert(attach("challenges", "world", "") == "attach")
  assert(attach("bank-menu", "connection", "") == "keep")
  assert(attach("bank-menu", "authentication", "") == "attach")
  assert(attach("bank-menu", "account-opening", "") == "attach")
  assert(attach("remote-view", "navigation", "records.read") == "attach")
  assert(attach("remote-view", "navigation", "menu") == "attach")
  assert(attach("remote-view", "reload", "menu") == "keep")
  assert(attach("remote-view", "navigation", "news.read") == "keep")
  assert(attach("links", "navigation", "") == "keep")
  return nil
end

local function lifecycle()
  local admit = host.desktop_task_attachment_admit
  assert(admit("entry", 0) and admit("reveal", 0))
  assert(admit("service", 0) and admit("service", 2))
  assert(not admit("reload", 2))
  return nil
end

return {cases = cases, attachment = attachment, lifecycle = lifecycle}
