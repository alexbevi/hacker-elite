-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("campaign_admission", "hacker-elite:software.campaign-programs", "")
  return nil
end

local function campaign_admission()
  for _, version in ipairs({1.0, 1.5, 2.5}) do
    assert(host.select("Revelation", version) == "revelation-release")
    assert(host.select("Faith", version) == "faith")
  end
  assert(host.select("revelation", 2.5) == "legacy")
  assert(host.select("Revelation_Tracker", 1.0) == "legacy")
  return nil
end

return {cases = cases, campaign_admission = campaign_admission}
