-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("saved_campaign_program", "hacker-elite:tasks.revelation-launch", "")
  return nil
end

local function saved_campaign_program()
  host.expect_strings("launch", "Revelation", "revelation")
  return host.prepare()
end

return {cases = cases, saved_campaign_program = saved_campaign_program}
