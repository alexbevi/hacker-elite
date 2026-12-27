-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(event)
  if event == "return" then
    return "return"
  end
  assert(event == "complete" or event == "retry", "Unknown gateway boot event")
  return "publish-desktop"
end

local function retry_prompt()
  return "hacker-elite:session.boot.desktop-failed"
end

return { handle = handle, retry_prompt = retry_prompt }
