-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("outcomes", "hacker-elite:voice-analysis-indicator", "")
  return nil
end

local function outcomes()
  for phase, indicator in pairs({awaiting = "off", playing = "off", denied = "off", granted = "on"}) do
    host.expect_text("waveform", phase)
    assert(host.layout("handle", phase) == indicator)
  end
  return nil
end

return {cases = cases, outcomes = outcomes}
