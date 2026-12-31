-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("uses_supported_recovery_phases", "hacker-elite:world.plot-recovery-phase-policy", "")
  return nil
end

local function uses_supported_recovery_phases()
  for _, phase in ipairs({"offline", "shutdown", "program"}) do
    assert(host.admits(phase, true))
    assert(not host.admits(phase, false))
  end
  assert(not host.admits("unknown", true))
  return nil
end

return {
  cases = cases,
  uses_supported_recovery_phases = uses_supported_recovery_phases,
}
