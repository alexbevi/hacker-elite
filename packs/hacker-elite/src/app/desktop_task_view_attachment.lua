-- SPDX-License-Identifier: GPL-3.0-or-later

local navigation_attachments = {
  challenges = true,
  ["remote-computer"] = true,
  password = true,
  ["voice-analysis"] = true,
  ["criminal-record"] = true,
  ["person-record"] = true,
}

local function attach(kind, handoff, operation)
  if handoff == "reload" then return "keep" end
  if handoff == "connection" and (kind == "remote-computer" or kind == "challenges") then
    return "clear"
  end
  if handoff == "world" then
    return kind == "challenges" and "attach" or "keep"
  end
  if navigation_attachments[kind] then return "attach" end
  if kind == "remote-view" and (operation == "menu" or operation == "records.read") then
    return "attach"
  end
  if kind == "bank-menu" and (handoff == "authentication" or handoff == "account-opening") then
    return "attach"
  end
  return "keep"
end

return {attach = attach}
